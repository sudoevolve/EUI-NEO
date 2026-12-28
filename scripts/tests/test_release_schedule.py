import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[2]


def load(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / 'scripts' / f'{name}.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


publisher = load('publish_release')
prepare = load('prepare_release')


class ScheduledReleaseTests(unittest.TestCase):
    def setUp(self):
        self.tag = 'v0.6.7'
        self.when = publisher.load_plan(ROOT / '.github/release-plan.json')[1]
        self.environment = patch.dict(os.environ, GH_REPO='owner/repo', EUI_RELEASE_TAG=self.tag)
        self.environment.start()
        self.addCleanup(self.environment.stop)

    def api(self, path, *args):
        if '/git/ref/' in path:
            return {'object': {'type': 'tag', 'sha': 'annotation'}}
        if '/git/tags/' in path:
            return {'object': {'type': 'commit', 'sha': 'commit'}}
        if '/actions/' in path:
            branch = 'main' if 'ci.yml' in path else self.tag
            return {'workflow_runs': [{'id': 10, 'head_sha': 'commit', 'head_branch': branch,
                                      'event': 'push', 'conclusion': 'success'}]}
        if '/releases?' in path:
            return [{'id': 42, 'tag_name': self.tag, 'draft': True, 'assets': [
                {'name': f'EUI-NEO-{self.tag}-{platform}-{arch}-{kind}.{ext}', 'size': 100, 'state': 'uploaded'}
                for platform, arch, ext in [('windows', 'x64', 'zip'), ('linux', 'x64', 'tar.gz'),
                                            ('macos', 'arm64', 'tar.gz')]
                for kind in ['runtime', 'sdk']]}]
        return {}

    def test_timezone(self):
        self.assertEqual(self.when.astimezone(publisher.timezone.utc).isoformat(), '2026-12-01T18:04:00+00:00')

    def test_complete_same_commit_is_ready(self):
        with patch.object(publisher, 'gh_api', side_effect=self.api):
            self.assertTrue(publisher.check_ready('owner/repo', self.tag)['draft'])

    def test_bad_ci_and_wrong_commit_block(self):
        for mutation in ['failed', 'wrong_sha', 'latest_pending']:
            def api(path, *args):
                data = self.api(path, *args)
                if 'ci.yml' in path:
                    if mutation == 'failed':
                        data['workflow_runs'][0]['conclusion'] = 'failure'
                    elif mutation == 'wrong_sha':
                        data['workflow_runs'][0]['head_sha'] = 'other'
                    else:
                        data['workflow_runs'].append({**data['workflow_runs'][0], 'id': 11, 'conclusion': None})
                return data
            with self.subTest(mutation=mutation), patch.object(publisher, 'gh_api', side_effect=api):
                with self.assertRaises(RuntimeError):
                    publisher.check_ready('owner/repo', self.tag)

    def test_missing_or_empty_asset_blocks(self):
        for empty in [False, True]:
            def api(path, *args):
                data = self.api(path, *args)
                if '/releases?' in path:
                    if empty:
                        data[0]['assets'][0]['size'] = 0
                    else:
                        data[0]['assets'].pop()
                return data
            with self.subTest(empty=empty), patch.object(publisher, 'gh_api', side_effect=api):
                with self.assertRaises(RuntimeError):
                    publisher.check_ready('owner/repo', self.tag)

    def run_main(self, arguments, now):
        return (patch.object(sys, 'argv', ['publish_release.py', '--plan', str(ROOT / '.github/release-plan.json'), *arguments]),
                patch.object(publisher.time, 'time', return_value=now))

    def test_no_early_publish_without_wait(self):
        argv, clock = self.run_main([], self.when.timestamp() - 30)
        with argv, clock, patch.object(publisher, 'gh_api') as api:
            with self.assertRaises(RuntimeError):
                publisher.main()
            api.assert_not_called()

    def test_outside_window_is_noop(self):
        for now in [self.when.timestamp() - 7200, self.when.timestamp() + 86400]:
            argv, clock = self.run_main(['--wait'], now)
            with argv, clock, patch.object(publisher, 'gh_api') as api:
                publisher.main()
                api.assert_not_called()

    def test_readiness_check_does_not_publish(self):
        argv, clock = self.run_main(['--check'], self.when.timestamp() - 7200)
        with argv, clock, patch.object(publisher, 'gh_api', side_effect=self.api) as api:
            publisher.main()
            self.assertTrue(all(not call.args[1:] for call in api.call_args_list))

    def test_publish_only_at_or_after_target(self):
        current = [self.when.timestamp() - 45]
        def sleep(seconds):
            current[0] += seconds
        def api(path, *args):
            if args:
                self.assertGreaterEqual(current[0], self.when.timestamp())
                self.assertIn('draft=false', args)
            return self.api(path, *args)
        with patch.object(sys, 'argv', ['publish_release.py', '--plan', str(ROOT / '.github/release-plan.json'), '--wait']), \
                patch.object(publisher.time, 'time', side_effect=lambda: current[0]), \
                patch.object(publisher.time, 'sleep', side_effect=sleep), \
                patch.object(publisher, 'gh_api', side_effect=api) as requests:
            publisher.main()
            self.assertEqual(sum(bool(call.args[1:]) for call in requests.call_args_list), 1)

    def test_failed_final_check_keeps_draft(self):
        argv, clock = self.run_main([], self.when.timestamp())
        with argv, clock, patch.object(publisher, 'check_ready', side_effect=RuntimeError('failed CI')), \
                patch.object(publisher, 'gh_api') as api:
            with self.assertRaises(RuntimeError):
                publisher.main()
            api.assert_not_called()

    def test_prepare_creates_only_draft(self):
        with tempfile.TemporaryDirectory() as directory:
            with patch.dict(os.environ, GITHUB_OUTPUT=str(Path(directory) / 'output'), EUI_RELEASE_TAG='v0.6.9'), \
                    patch.object(prepare.subprocess, 'run') as run:
                run.side_effect = [subprocess.CompletedProcess([], 1, '', 'not found'),
                                   subprocess.CompletedProcess([], 0)]
                prepare.main()
                self.assertIn('--draft', run.call_args.args[0])
                self.assertIn('scheduled=false', (Path(directory) / 'output').read_text())

    def test_release_inputs_match_project_version_and_have_notes(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'CMakeLists.txt').write_text('project(EUI-NEO VERSION 0.6.9)\n', encoding='utf-8')
            notes = root / 'docs' / 'releases' / 'v0.6.9.md'
            notes.parent.mkdir(parents=True)
            notes.write_text('# EUI-NEO v0.6.9\n', encoding='utf-8')
            self.assertEqual(prepare.validate_release_inputs('v0.6.9', root), notes)
            prerelease_notes = root / 'docs' / 'releases' / 'v0.6.9-rc1.md'
            prerelease_notes.write_text('# EUI-NEO v0.6.9-rc1\n', encoding='utf-8')
            self.assertEqual(prepare.validate_release_inputs('v0.6.9-rc1', root), prerelease_notes)

    def test_release_inputs_reject_mismatched_tag_and_empty_notes(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'CMakeLists.txt').write_text('project(EUI-NEO VERSION 0.6.9)\n', encoding='utf-8')
            notes = root / 'docs' / 'releases' / 'v0.6.9.md'
            notes.parent.mkdir(parents=True)
            notes.write_text('  \n', encoding='utf-8')
            with self.assertRaises(RuntimeError):
                prepare.validate_release_inputs('v0.6.8', root)
            with self.assertRaises(RuntimeError):
                prepare.validate_release_inputs('v0.6.9', root)


if __name__ == '__main__':
    unittest.main()
