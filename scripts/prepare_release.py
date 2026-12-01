"""Create a draft before builders upload assets; scheduled tags stay unpublished."""
import json
import os
from pathlib import Path
import re
import subprocess


def main():
    tag = os.environ['EUI_RELEASE_TAG']
    if not re.fullmatch(r'v\d+\.\d+\.\d+(?:[-.][A-Za-z0-9.-]+)?', tag):
        raise ValueError('Invalid release tag')
    plan_path = Path('.github/release-plan.json')
    plan = json.loads(plan_path.read_text(encoding='utf-8')) if plan_path.exists() else {}
    scheduled = plan.get('tag') == tag
    with open(os.environ['GITHUB_OUTPUT'], 'a', encoding='utf-8') as output:
        output.write(f'scheduled={str(scheduled).lower()}\n')
    existing = subprocess.run(['gh', 'release', 'view', tag, '--json', 'isDraft'],
                              text=True, capture_output=True)
    if existing.returncode == 0:
        if scheduled and not json.loads(existing.stdout)['isDraft']:
            raise RuntimeError('Scheduled release is already public')
        return
    notes = Path('docs/releases') / f'{tag}.md'
    args = ['gh', 'release', 'create', tag, '--verify-tag', '--draft',
            '--title', f'EUI-NEO {tag}']
    args += ['--notes-file', str(notes)] if notes.exists() else ['--notes', '']
    subprocess.run(args, check=True)


if __name__ == '__main__':
    main()
