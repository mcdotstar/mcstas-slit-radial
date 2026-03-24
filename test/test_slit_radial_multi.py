"""Tests for the Slit_radial_multi McStas component.

The test instrument is built entirely within this Python file using the
mccode-antlr Assembler API together with a minimal, fully deterministic
neutron source component defined here as an inline string registered via
the mccode-antlr InMemoryRegistry (no disk I/O required).

Tests
-----
test_component_parses
    Verifies that mccode-antlr can load and parse the .comp file without a
    C compiler.

test_component_compiles
    Builds and runs a trivial instrument that contains the component.
    Skipped when no working C compiler is available.

test_single_slit_transmission
    A neutron passing through the open slit area should scatter successfully.
    Skipped when no working C compiler is available.

test_particle_blocked_between_slits
    A neutron aimed at the region between two slits should be absorbed.
    Skipped when no working C compiler is available.
"""
from __future__ import annotations

from textwrap import dedent

from .utilities import compiled, repo_registry, compile_and_run

# ---------------------------------------------------------------------------
# Inline component: a minimal, fully deterministic neutron source.
# Emits one neutron per event from inside a cylinder at the source position,
# with fixed velocity.
# ---------------------------------------------------------------------------
_TRIVIAL_SOURCE_COMP = dedent("""\
    DEFINE COMPONENT TrivialSource
    SETTING PARAMETERS (double velocity=2200.0, double x_in=0.0, double z_in=0.5)
    TRACE
    %{
      x = x_in; y = 0; z = z_in;
      vx = 0; vy = 0; vz = velocity;
      t = 0.0;
      p = 1.0;
      SCATTER;
    %}
    END
""")

_TRIVIAL_RADIAL_SOURCE_COMP = dedent("""\
    DEFINE COMPONENT TrivialRadialSource
    SETTING PARAMETERS (double velocity=2200.0, double a_min=0., double a_max=360., double a_step=10.)
    DECLARE
    %{
    int count;
    %}
    INITIALIZE %{
    count = 0;
    %}                         
    TRACE
    %{
      double angle = a_min + (a_step * count++);
        if (angle > a_max) {
            count = 0;
            angle = a_min;
        }
      double angle_rad = angle * DEG2RAD;
      x = 0.; y = 0.; z = 0.;
      vx = velocity * sin(angle_rad);
      vy = 0.; 
      vz = velocity * cos(angle_rad);
    %}
    END
""")


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------


def _make_registries():
    from mccode_antlr.reader.registry import InMemoryRegistry
    src_reg = InMemoryRegistry('trivial_src')
    src_reg.add_comp('TrivialSource', _TRIVIAL_SOURCE_COMP)
    src_reg.add_comp('TrivialRadialSource', _TRIVIAL_RADIAL_SOURCE_COMP)
    return [src_reg, repo_registry()]


# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------

def test_component_parses():
    """mccode-antlr can read and parse Slit_radial_multi.comp.

    This test does not require a C compiler.
    It only checks that the McCode DSL syntax is valid and all sections
    (DEFINE, SETTING PARAMETERS, INITIALIZE, TRACE, …)
    are parseable.
    """
    from pathlib import Path
    from git import Repo, InvalidGitRepositoryError
    from mccode_antlr import Flavor
    from mccode_antlr.reader import Reader

    try:
        root = Path(Repo('.', search_parent_directories=True).working_tree_dir)
    except InvalidGitRepositoryError as exc:
        raise RuntimeError(f"Could not locate repository root: {exc}") from exc

    comp_path = root / 'Slit_radial_multi.comp'
    assert comp_path.exists(), f"Component file not found: {comp_path}"

    reader = Reader(registries=[repo_registry()], flavor=Flavor.MCSTAS)
    comp = reader.get_component('Slit_radial_multi')
    assert comp is not None
    assert comp.name == 'Slit_radial_multi'


@compiled
def test_component_compiles():
    """A minimal instrument containing Slit_radial_multi compiles and runs.

    The instrument places the component with a single slit and a simple
    deterministic source. Verifies basic compilation and execution.
    """
    from mccode_antlr import Flavor
    from mccode_antlr.assembler import Assembler

    assembler = Assembler(
        'SlitRadialMultiCompileTest',
        registries=_make_registries(),
        flavor=Flavor.MCSTAS,
    )

    assembler.initialize('printf("slit_radial_multi_compile_test_start\\n");')

    src = assembler.component(
        'origin', 'TrivialSource',
        at=([0, 0, 0], 'ABSOLUTE'),
    )
    assembler.component(
        'slit', 'Slit_radial_multi',
        at=([0, 0, 0], src),
        parameters={
            'radius': 1.0,
            'number': 1,
            'slit_width': 0.1,
            'slit_spacing': 0,
            'height': 0.1,
            'offset': 0,
        },
    )

    instr = assembler.instrument
    results = compile_and_run(instr, ncount=10, seed=1)
    assert 'slit_radial_multi_compile_test_start' in results['output']


@compiled
def test_single_slit_transmission():
    """A neutron aimed through an open slit should scatter successfully.

    The component is configured with a single slit centered at +z axis
    (angle = 0). A neutron emitted from z=0.5 with velocity pointing in +z
    will intersect the slit at the cylinder surface and should scatter.
    """
    from mccode_antlr import Flavor
    from mccode_antlr.assembler import Assembler

    assembler = Assembler(
        'SlitRadialMultiTransmissionTest',
        registries=_make_registries(),
        flavor=Flavor.MCSTAS,
    )

    assembler.initialize('printf("slit_transmission_test_start\\n");')

    src = assembler.component(
        'origin', 'TrivialSource',
        at=([0, 0, 0], 'ABSOLUTE'),
        parameters={'x_in': 0.0, 'z_in': 0.5, 'velocity': 2200.0},
    )
    
    assembler.component(
        'slit', 'Slit_radial_multi',
        at=([0, 0, 0], src),
        parameters={
            'radius': 1.0,      # cylinder at 1 m radius
            'number': 1,         # single slit
            'slit_width': 0.2,   # wide slit, ±0.1 rad
            'slit_spacing': 0,
            'height': 0.2,       # ±0.1 m in y
            'offset': 0,         # slit centered at 0 rad (along +z)
        },
    )

    assembler.component("detector", "PSD_monitor",
        at=([0, 0, 2], 'ABSOLUTE'),
        parameters={'xwidth': 0.5, 'yheight': 0.5, 'nx': 1, 'ny': 1},
    )

    instr = assembler.instrument
    results = compile_and_run(instr, ncount=10, seed=1)
    text = results['output']
    assert 'slit_transmission_test_start' in text, (
        f"Sentinel missing from output:\n{text}"
    )
    assert 'detector_N=10' in text, (
        f"Expected 10 neutrons in detector output, but got:\n{text}"
    )

    data = results['data']['detector']
    print(data)
    assert data['I'].values.sum() == 10, "Neutron was not transmitted through the slit"



@compiled
def test_particle_blocked_between_slits():
    """A neutron aimed between two slits should be absorbed.

    The component is configured with two slits 180° apart (one at +z,
    one at -z). A neutron is emitted at an angle exactly between them
    and should be absorbed.
    """
    from mccode_antlr import Flavor
    from mccode_antlr.assembler import Assembler
    import math

    assembler = Assembler(
        'SlitRadialMultiBlockedTest',
        registries=_make_registries(),
        flavor=Flavor.MCSTAS,
    )

    assembler.initialize('printf("slit_blocked_test_start\\n");')

    # Neutron aimed at +x direction (angle π/2 from +z axis)
    # This is exactly between the two slits at 0 and π
    src = assembler.component(
        'origin', 'TrivialSource',
        at=([0, 0, 0], 'ABSOLUTE'),
        parameters={'x_in': 1.0, 'z_in': 0.0, 'velocity': 2200.0},
    )

    # Two slits: one at 0 (along +z), one at π (along -z)
    assembler.component(
        'slit', 'Slit_radial_multi',
        at=([0, 0, 0], src),
        parameters={
            'radius': 1.0,
            'number': 2,
            'slit_width': 0.1,      # narrow slits
            'slit_spacing': math.pi, # π radians apart (180°)
            'height': 0.2,
            'offset': 0,
        },
    )

    assembler.component("detector", "PSD_monitor",
        at=([0, 0, 2], 'ABSOLUTE'),
        parameters={'xwidth': 0.5, 'yheight': 0.5, 'nx': 1, 'ny': 1},
    )

    instr = assembler.instrument
    results = compile_and_run(instr, ncount=10, seed=1)
    text = results['output']
    assert 'slit_blocked_test_start' in text, (
        f"Sentinel missing from output:\n{text}"
    )
    assert 'detector_N=0' in text, (
        f"Expected 0 neutrons in detector output, but got:\n{text}"
    )


@compiled
def test_positions_vector_input():
    """Test that vector inputs for slit positions are handled correctly."""
    from mccode_antlr import Flavor
    from mccode_antlr.assembler import Assembler
    import math

    assembler = Assembler(
        'SlitRadialMultiVectorInputTest',
        registries=_make_registries(),
        flavor=Flavor.MCSTAS,
    )

    assembler.initialize('printf("slit_vector_input_test_start\\n");')

    src = assembler.component(
        'origin', 'TrivialRadialSource',
        at=([0, 0, 0], 'ABSOLUTE'),
        parameters={'a_min': 0.0, 'a_max': 100.0, 'a_step': 1.},
    )


    positions = [(5+x) * math.pi / 180 for x in range(0, 90, 10)]  # 0°, 10°, ..., 80° in radians
    slits_name = 'slits'
    declared_positions = f'{slits_name}_positions'
    assembler.declare_array('double', declared_positions, positions, source=__file__, line=173)
    slits = assembler.component(slits_name, 'Slit_radial_multi', at=((0, 0, 0,), src))
    slits.set_parameters(
        slit_width=0.5 * math.pi / 180,
        number=len(positions), 
        radius=1.0, 
        height=0.2,
        positions=declared_positions
    )
    # `slit` is >=0 iff scattered.
    # This could be `secondary_cassette = 1 + slit;` unambiguously
    slits.EXTEND("if (SCATTERED) printf(\"slit=%d\\n\", slit);")


    assembler.component("detector", "PSD_monitor",
        at=([0, 0, 2], 'ABSOLUTE'),
        parameters={'xwidth': 0.5, 'yheight': 0.5, 'nx': 1, 'ny': 1},
    )

    instr = assembler.instrument
    results = compile_and_run(instr, ncount=101, seed=1)
    text = results['output']
    assert 'slit_vector_input_test_start' in text, (
        f"Sentinel missing from output:\n{text}"
    )
    # Each slit should be passed exactly one time
    for i in range(len(positions)):
        assert text.count(f'slit={i}') == 1, (
            f"Expected slit={i} in output, but got:\n{text}"
        )

    print(results['data'])
