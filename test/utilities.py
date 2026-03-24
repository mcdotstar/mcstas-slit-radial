from pathlib import Path


def compiled(method):
    """Decorator: skip test if no working C compiler is available."""
    from pytest import mark
    from mccode_antlr.compiler.check import simple_instr_compiles
    if simple_instr_compiles('cc'):
        return method

    @mark.skip(reason=f"A working C compiler is required for {method.__name__}")
    def skipped(*args, **kwargs):
        pass

    return skipped


def repo_registry():
    """Return a LocalRegistry pointing at the root of this git repository."""
    from git import Repo, InvalidGitRepositoryError
    from mccode_antlr.reader.registry import LocalRegistry
    try:
        repo = Repo('.', search_parent_directories=True)
        return LocalRegistry('slit_radial_multi', repo.working_tree_dir)
    except InvalidGitRepositoryError as exc:
        raise RuntimeError(f"Could not locate repository root: {exc}") from exc


def compile_and_run(instr, ncount: int, parameters: dict | None = None, seed: int = 1) -> dict:
    """Compile *instr* and run it with the given parameters.

    Returns dict with 'output' (str of stdout) and 'data' (RunOutput object).
    A RuntimeError is raised by mccode_antlr on compilation or run failure.
    """
    from mccode_antlr.run import McStas

    sim = McStas(instr)
    _ = sim.compile()
    result = sim.run(parameters, ncount=ncount, seed=seed)
    
    # result is a RunOutput object with .stdout (str) attribute
    return {'output': result.stdout, 'data': result}
