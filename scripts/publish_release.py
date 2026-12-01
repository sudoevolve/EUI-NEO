"""Publish a prepared draft at its configured time after CI and asset checks."""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import subprocess
import time


def gh_api(path, *args):
    result = subprocess.run(['gh', 'api', path, *args], check=True,
                            text=True, capture_output=True)
    return json.loads(result.stdout)


def load_plan(path):
    plan = json.loads(Path(path).read_text(encoding='utf-8'))
    if not re.fullmatch(r'v\d+\.\d+\.\d+', plan['tag']):
        raise ValueError('Invalid scheduled release tag')
    when = datetime.fromisoformat(plan['publish_at'])
    if when.utcoffset() is None:
        raise ValueError('Release time must include its timezone')
    return plan['tag'], when


def check_ready(repo, tag):
    base = f'repos/{repo}'
    ref = gh_api(f'{base}/git/ref/tags/{tag}')['object']
    while ref['type'] == 'tag':
        ref = gh_api(f'{base}/git/tags/{ref["sha"]}')['object']
    sha = ref['sha']
    if ref['type'] != 'commit':
        raise RuntimeError('Release tag does not point to a commit')
    for workflow, branch in [('ci.yml', 'main'), ('release.yml', tag)]:
        runs = gh_api(f'{base}/actions/workflows/{workflow}/runs?head_sha={sha}&per_page=100')['workflow_runs']
        matching = [run for run in runs if run['head_sha'] == sha and
                    run['head_branch'] == branch and run['event'] == 'push']
        if not matching or max(matching, key=lambda run: run['id'])['conclusion'] != 'success':
            raise RuntimeError(f'{workflow} has not passed for {tag} ({sha})')
    # GitHub 的按 tag 查询接口不返回草稿；认证后的 release 列表包含草稿。
    releases = gh_api(f'{base}/releases?per_page=100')
    release = next((item for item in releases if item['tag_name'] == tag), None)
    if release is None:
        raise RuntimeError(f'Release draft not found: {tag}')
    expected = {f'EUI-NEO-{tag}-{platform}-{arch}-{kind}.{extension}'
                for platform, arch, extension in [('windows', 'x64', 'zip'),
                                                  ('linux', 'x64', 'tar.gz'),
                                                  ('macos', 'arm64', 'tar.gz')]
                for kind in ['runtime', 'sdk']}
    assets = {asset['name'] for asset in release['assets'] if asset['size'] > 0 and asset['state'] == 'uploaded'}
    if not expected.issubset(assets):
        raise RuntimeError(f'Missing release assets: {sorted(expected - assets)}')
    return release


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--plan', default='.github/release-plan.json')
    parser.add_argument('--wait', action='store_true')
    parser.add_argument('--check', action='store_true', help='Validate readiness without publishing or waiting')
    args = parser.parse_args()
    tag, when = load_plan(args.plan)
    remaining = when.timestamp() - time.time()
    if not args.check and (remaining > 75 * 60 or remaining < -6 * 3600):
        print('Outside the scheduled publication window; no change.', flush=True)
        return
    repo = os.environ['GH_REPO']
    if args.check:
        release = check_ready(repo, tag)
        print(f'{tag}: checks passed; draft={release["draft"]}; publish_at={when.isoformat()}')
        return
    if remaining > 0 and not args.wait:
        raise RuntimeError('Release time has not arrived')
    # Retry incomplete builds while waiting. A failed or incomplete check at publication time leaves the draft intact.
    while True:
        remaining = when.timestamp() - time.time()
        try:
            release = check_ready(repo, tag)
            break
        except (RuntimeError, subprocess.CalledProcessError) as error:
            if remaining <= 0:
                raise
            print(f'Not ready: {error}; checking again in 30 seconds.', flush=True)
            time.sleep(min(30, remaining))
    if not release['draft']:
        print(f'{tag} is already public; no change.', flush=True)
        return
    print(f'{tag} verified. Waiting until {when.isoformat()}.', flush=True)
    while time.time() < when.timestamp():
        time.sleep(max(0, min(30, when.timestamp() - time.time())))
    # Recheck after the wait so a failed rerun or removed asset cannot be published.
    release = check_ready(repo, tag)
    if release['draft']:
        gh_api(f'repos/{repo}/releases/{release["id"]}', '--method', 'PATCH',
               '-F', 'draft=false', '-f', 'make_latest=true')
        print(f'Published {tag} at {datetime.now(timezone.utc).isoformat()}', flush=True)


if __name__ == '__main__':
    main()
