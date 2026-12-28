"""Create a draft before builders upload assets; scheduled tags stay unpublished."""
import json
import os
from pathlib import Path
import re
import subprocess


def validate_release_inputs(tag, root=Path('.')):
    root = Path(root)
    cmake = (root / 'CMakeLists.txt').read_text(encoding='utf-8')
    match = re.search(r'^project\(EUI-NEO\s+VERSION\s+(\d+\.\d+\.\d+)', cmake, re.MULTILINE)
    if not match:
        raise RuntimeError('Could not read EUI-NEO project version from CMakeLists.txt')
    expected_tag = f'v{match.group(1)}'
    tag_match = re.fullmatch(r'v(\d+\.\d+\.\d+)(?:[-.][A-Za-z0-9.-]+)?', tag)
    if not tag_match or f'v{tag_match.group(1)}' != expected_tag:
        raise RuntimeError(f'Release tag {tag} does not match CMake project version {expected_tag}')
    notes = root / 'docs' / 'releases' / f'{tag}.md'
    if not notes.is_file() or not notes.read_text(encoding='utf-8').strip():
        raise RuntimeError(f'Missing or empty release notes: {notes}')
    return notes


def main():
    tag = os.environ['EUI_RELEASE_TAG']
    if not re.fullmatch(r'v\d+\.\d+\.\d+(?:[-.][A-Za-z0-9.-]+)?', tag):
        raise ValueError('Invalid release tag')
    notes = validate_release_inputs(tag)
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
    args = ['gh', 'release', 'create', tag, '--verify-tag', '--draft',
            '--title', f'EUI-NEO {tag}']
    args += ['--notes-file', str(notes)] if notes.exists() else ['--notes', '']
    subprocess.run(args, check=True)


if __name__ == '__main__':
    main()
