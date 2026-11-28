// Is index.html's text all there, in English and in Thai?
//
// Every text on the page (data-i18n) has an English and a Thai string in js/i18n.js; the English that
// index.html is written with, which a browser without JavaScript or a search engine reads, is i18n.js's
// English; the Thai is in Thai; a text's links go to the same places in both languages; and the FAQ goes
// 1, 2, 3…, a question and its answer each. The FAQ is written four times (index.html, and i18n.js in
// two languages, around the same links): the copies can drift apart with every other check passing.
//
//   node ml-dev/filmos/web/i18ntest.mjs [site dir]      default: site
//
// Needs Playwright (pageserve.mjs). Not the film OS: the page's text doesn't come from it.

import { resolve } from 'node:path';
import { serve, browser } from './pageserve.mjs';

const ROOT = resolve(process.argv[2] || 'site');
const SAME = new Set([]);      // texts that are rightly the same in both languages (none yet)

const server = await serve(ROOT);
const url = `http://127.0.0.1:${server.address().port}/`;
const b = await browser();
const problems = [];
const check = (what, wrong) => {
  console.log(`${wrong.length ? 'FAIL' : 'ok  '} ${what}${wrong.length ? ': ' + wrong.join(', ') : ''}`);
  problems.push(...wrong.map((w) => `${what}: ${w}`));
};
try {
  const page = await (await b.newContext({ locale: 'en-US' })).newPage();
  await page.goto(url);
  // index.html as written, and each of its texts in the two languages, from the page's own i18n.js
  const got = await page.evaluate(async () => {
    const m = await import('/js/i18n.js');
    const doc = new DOMParser().parseFromString(await (await fetch('/index.html')).text(), 'text/html');
    const frag = (h) => { const t = document.createElement('template'); t.innerHTML = h; return t; };
    const norm = (h) => frag(h).innerHTML.replace(/\s+/g, ' ').trim();
    const links = (h) => [...frag(h).content.querySelectorAll('a')].map((a) => a.getAttribute('href')).sort();
    const ids = [...new Set([...doc.querySelectorAll('[data-i18n]')].map((el) => el.dataset.i18n))];
    const html = Object.fromEntries([...doc.querySelectorAll('[data-i18n]')].map((el) => [el.dataset.i18n, el.innerHTML]));
    const inLang = (l) => {
      if (m.currentLang() !== l) m.toggleLang();
      return Object.fromEntries(ids.map((id) => [id, m.T(id)]));
    };
    const en = inLang('en'), th = inLang('th');
    return {
      texts: ids.map((id) => ({
        id, html: norm(html[id]), en: norm(en[id]), th: norm(th[id]),
        links: [links(html[id]), links(en[id]), links(th[id])],
      })),
      faq: [...doc.querySelectorAll('#faq details')].map((d) => [d.querySelector('summary')?.dataset.i18n, d.querySelector('p')?.dataset.i18n]),
    };
  });
  const { texts, faq } = got;

  check(`${texts.length} texts have an English string`, texts.filter((t) => t.en === t.id).map((t) => t.id));
  check(`index.html's English is i18n.js's`, texts.filter((t) => t.en !== t.id && t.html !== t.en).map((t) => t.id));
  check('every text has a Thai string, in Thai', texts.filter((t) => !SAME.has(t.id) &&
    (t.th === t.en || !/\p{Script=Thai}/u.test(t.th))).map((t) => t.id));
  const linked = texts.filter((t) => t.links.some((l) => l.length));
  check(`${linked.length} texts' links go to the same places in index.html, English and Thai`,
    linked.filter((t) => new Set(t.links.map((l) => JSON.stringify(l))).size > 1)
      .map((t) => `${t.id} (${t.links.map((l) => l.join(' ') || 'none').join(' / ')})`));
  check(`the FAQ: ${faq.length} questions, each with its answer, in order`,
    [...(faq.length ? [] : ['no questions in #faq']),
     ...faq.flatMap(([q, a], i) => (q === `faq.${i + 1}.q` && a === `faq.${i + 1}.a` ? [] : [`question ${i + 1} is ${q} / ${a}`]))]);
} catch (e) {
  problems.push(e.message);
} finally {
  await b.close();
  server.close();
}
if (problems.length) {
  console.log(`i18ntest: FAILED\n${problems.map((p) => `  ${p}`).join('\n')}`);
  process.exit(1);
}
console.log('i18ntest: all passed');
