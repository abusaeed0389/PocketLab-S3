// Language switching. Strings live in lang/en.js and lang/bn.js.
(function () {
  const PL = (window.PL = window.PL || {});
  let lang = 'en';
  try { lang = localStorage.getItem('pl-lang') || (navigator.language.startsWith('bn') ? 'bn' : 'en'); } catch (e) { /* storage blocked */ }
  PL.t = (key, vars) => {
    let s = window.PL_LANG[lang][key] || window.PL_LANG.en[key] || key;
    for (const k in vars || {}) s = s.replace('{' + k + '}', vars[k]);
    return s;
  };
  PL.applyLang = (root) => {
    document.documentElement.lang = lang;
    for (const el of (root || document).querySelectorAll('[data-i18n]')) el.textContent = PL.t(el.dataset.i18n);
    for (const el of (root || document).querySelectorAll('[data-i18n-label]')) el.setAttribute('aria-label', PL.t(el.dataset.i18nLabel));
    // the switch button is written in the other language
    const sw = document.getElementById('lang');
    if (sw) sw.lang = lang === 'en' ? 'bn' : 'en';
  };
  PL.toggleLang = () => {
    lang = lang === 'en' ? 'bn' : 'en';
    try { localStorage.setItem('pl-lang', lang); } catch (e) { /* storage blocked */ }
    PL.applyLang();
    document.dispatchEvent(new Event('pl:lang'));
  };
})();
