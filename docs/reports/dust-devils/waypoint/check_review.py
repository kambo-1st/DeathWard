"""Check Linux launch selection and private copies against both staged builds.

Run from the repository root with the Windows review directory as the argument.
Native save loading runs separately in stage-canyon-moments.py.
"""
import contextlib
import io
from pathlib import Path
import runpy
import sys
import tempfile
from unittest.mock import patch


def check(windows):
    root = Path('build/waypoint').resolve()
    cli = Path('scripts/canyon-review.py').resolve()
    run = runpy.run_path(str(cli))['main']
    targets = ('perch', 'camp', 'ford', 'span', 'dust', 'pursuit', 'landing', 'rail-yard', 'northwest', 'guardian')
    launchers = ('Perch', 'Camp', 'River', 'Span', 'Dust', 'Pursuit', 'Stair', 'Rail Yard', 'Northwest', 'Guardian')
    for index, (site, launcher) in enumerate(zip(targets, launchers), 1):
        save = 'landing/landing.save' if site == 'landing' else f'sites/{site}.save'
        assert (windows / save).stat().st_size
        assert (windows / f'Play {launcher}.cmd').stat().st_size
        test(run, root, '--step', str(index), save)
    for slot in '1234567890':
        save = f'late/{slot}.save'
        assert (windows / save).stat().st_size
        test(run, root, '--late', slot, save)
    test(run, root, '--site', 'ambush', 'sites/ambush.save')
    for flags in [['--step', '0'], ['--step', '11'], ['--step', '7', '--landing'],
                  ['--step', '1', '--late', '0'], ['--step', '8', '--site', 'camp']]:
        with patch.object(sys, 'argv', [str(cli), *flags]), contextlib.redirect_stderr(io.StringIO()):
            with patch('os.execv') as start, patch('subprocess.call') as launch:
                try:
                    run()
                except SystemExit as exc:
                    assert exc.code == 2 and not start.called and not launch.called
                else:
                    raise AssertionError(flags)
    print('PASS invalid and conflicting arguments')


def test(run, root, flag, value, source):
    make = tempfile.mkdtemp
    with tempfile.TemporaryDirectory() as work:
        def reserve(prefix, dir):
            assert dir == root
            return make(prefix=prefix, dir=work)

        # A successful execv never returns to the fallback subprocess.call.
        with (patch.object(sys, 'argv', ['canyon-review.py', flag, value, '--mute']),
              patch('tempfile.mkdtemp', reserve), patch('os.chdir') as cwd,
              patch('subprocess.call') as launch, patch('os.execv', side_effect=SystemExit(0)) as start,
              contextlib.redirect_stdout(io.StringIO())):
            try:
                run()
            except SystemExit as exc:
                assert exc.code == 0
        launch.assert_not_called()
        cwd.assert_called_once_with(root)
        start.assert_called_once()
        executable, command = start.call_args.args
        assert Path(executable) == root / 'deathward'
        assert command == [str(executable), '--canyon-expedition', '--save', command[3], '--mute', '--short-dev']
        copy = Path(command[3])
        assert copy.parent.parent == Path(work) and copy.read_bytes() == (root / source).read_bytes()
    print('PASS', flag, value, source)


if __name__ == '__main__':
    check(Path(sys.argv[1]))
