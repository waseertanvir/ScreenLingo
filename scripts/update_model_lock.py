"""Developer tool, run with `python3 -I scripts/update_model_lock.py`. Rebuilds models/models.lock.json with OCR and translation models.

Translation models are the ones Firefox desktop release would download from
Mozilla's Remote Settings today: for each language into English, the highest
version that is not limited to nightly, beta or Android. Each record carries
the attachment's SHA-256 and an immutable CDN location. Run from the
repository root.
"""
import collections
import json
import pathlib
import urllib.request

SETTINGS = 'https://firefox.settings.services.mozilla.com/v1'
RECORDS = f'{SETTINGS}/buckets/main/collections/translations-models/records'
ATTACHMENTS = 'https://firefox-settings-attachments.cdn.mozilla.net/'
DESKTOP_RELEASE_FILTERS = {'', "env.appinfo.OS != 'Android' || env.channel != 'release'"}
REQUIRED_TYPES = {'model', 'lex', 'vocab'}

old_lock = json.loads(pathlib.Path('models/models.lock.json').read_text())


def tesseract_entries():
    files = old_lock['files'] if 'files' in old_lock else old_lock['tesseract']['files']
    for file in files:
        if file.get('source', 'tesseract') != 'tesseract':
            continue
        path = file['path']
        group = 'always' if path == 'osd.traineddata' else pathlib.PurePath(path).stem
        yield {'source': 'tesseract', 'group': group, 'path': path,
               'installAs': f'tesseract/{path}', 'size': file['size'], 'sha256': file['sha256']}


def version_key(version):
    return tuple(int(part) for part in version.split('.'))


def release_records():
    with urllib.request.urlopen(RECORDS) as response:
        records = json.load(response)['data']
    return [r for r in records
            if r['toLang'] == 'en'
            and r.get('filter_expression', '') in DESKTOP_RELEASE_FILTERS
            and r['version'].replace('.', '').isdigit()]


def newest_complete_versions(records):
    grouped = collections.defaultdict(lambda: collections.defaultdict(list))
    for record in records:
        grouped[record['fromLang']][record['version']].append(record)
    chosen = {}
    for language, versions in sorted(grouped.items()):
        for version in sorted(versions, key=version_key, reverse=True):
            files = versions[version]
            if REQUIRED_TYPES <= {f['fileType'] for f in files}:
                chosen[language] = (version, files)
                break
    return chosen


def translation_entries():
    for language, (version, files) in newest_complete_versions(release_records()).items():
        for record in sorted(files, key=lambda r: r['fileType']):
            attachment = record['attachment']
            yield {'source': 'translation', 'group': language, 'version': version,
                   'kind': record['fileType'], 'path': attachment['location'],
                   'installAs': f"translation/{language}-en/{attachment['filename']}",
                   'size': attachment['size'], 'sha256': attachment['hash']}


lock = {
    'sources': {
        'tesseract': {
            'description': 'tessdata_fast, tag 4.1.0',
            'baseUrl': 'https://raw.githubusercontent.com/tesseract-ocr/tessdata_fast/'
                       '65727574dfcd264acbb0c3e07860e4e9e9b22185/',
        },
        'translation': {
            'description': 'Firefox Translations models (Remote Settings collection '
                           'main/translations-models), into English, desktop release channel',
            'baseUrl': ATTACHMENTS,
        },
    },
    'files': list(tesseract_entries()) + list(translation_entries()),
}
pathlib.Path('models/models.lock.json').write_text(json.dumps(lock, indent=2) + '\n')

translations = [f for f in lock['files'] if f['source'] == 'translation']
languages = sorted({f['group'] for f in translations})
print(len(lock['files']), 'files;', len(languages), 'translation languages:', ' '.join(languages))
print('translation download size: %.0f MB' % (sum(f['size'] for f in translations) / 1e6))
print('versions:', dict(collections.Counter(f['version'] for f in translations if f['kind'] == 'model')))
