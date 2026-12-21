// Exercise the page's actual parser against the MeshCore QR format without a board.
const assert = require('node:assert/strict')
const page = require('node:fs').readFileSync(__dirname + '/../web/index.html', 'utf8')
const source = page.slice(page.indexOf('function parseContactLink('), page.indexOf('function previewContact('))
const parse = require('node:vm').runInNewContext(source + '\nparseContactLink', {URL, TextEncoder})
const key = 'ab'.repeat(32)
const link = 'meshcore://contact/add?name=A+B%2B%26%D0%AF&public_key=' + key.toUpperCase() + '&type='
for (const type of [1, 2, 3, 4]) {
  assert.deepEqual({...parse(link + type)}, {key, name:'A B+&Я', type})
}
for (const raw of [link, link+'5', link+'1&type=2', link+'1&public_key='+key,
                   link.replace('contact','channel')+'1', link.replace('AB','XX')+'1',
                   link.replace('AB','')+'1', link.replace('A+B','%00')+'1',
                   link.replace('A+B','я'.repeat(16))+'1', 'meshcore://contact/add?name=A&type=1']) {
  assert.equal(parse(raw), null)
}
console.log('PASS MeshCore contact links')
