const menu = document.querySelector('.menu');
const nav = document.querySelector('nav');
const links = [...document.querySelectorAll('#links a')];
const mobile = matchMedia('(max-width:760px)');
const reduce = matchMedia('(prefers-reduced-motion:reduce)');

function closeMenu() {
  menu.setAttribute('aria-expanded', 'false');
}
function sizeMenu() {
  menu.hidden = !mobile.matches;
  closeMenu();
}
menu.addEventListener('click', () => {
  menu.setAttribute('aria-expanded', menu.getAttribute('aria-expanded') !== 'true');
});
document.addEventListener('click', event => {
  if (!menu.contains(event.target)) closeMenu();
});
nav.addEventListener('keydown', event => {
  if (event.key === 'Escape' && menu.getAttribute('aria-expanded') === 'true') {
    closeMenu();
    menu.focus();
  }
});
nav.addEventListener('focusout', event => {
  if (!nav.contains(event.relatedTarget)) closeMenu();
});
mobile.addEventListener('change', sizeMenu);
sizeMenu();

const sections = links.map(link => document.querySelector(link.hash));
sections.push(document.querySelector('#play'));
function updateNav() {
  const index = sections.findLastIndex(section => section.getBoundingClientRect().top <= innerHeight * .35);
  links.forEach((link, i) => {
    if (i === index) link.setAttribute('aria-current', 'location');
    else link.removeAttribute('aria-current');
  });
}
window.addEventListener('scroll', updateNav, {passive:true});
window.addEventListener('resize', updateNav);
updateNav();

// Keep one engineering photo next to its notes. Without JS all four disclosures work independently.
const panels = [...document.querySelectorAll('.hardware details')];
for (const panel of panels) {
  panel.querySelector('summary').addEventListener('click', event => {
    event.preventDefault();
    if (panel.open) return;
    panels.forEach(item => item.open = item === panel);
    const trace = panel.querySelector('.strand');
    if (trace && !reduce.matches) {
      const length = trace.getTotalLength();
      trace.animate([{strokeDasharray:length, strokeDashoffset:length}, {strokeDasharray:length, strokeDashoffset:0}], 1850);
    }
    // Switching panels on mobile can move the new heading above the screen.
    if (panel.getBoundingClientRect().top < nav.offsetHeight) panel.scrollIntoView({block:'start'});
  });
}

const film = document.querySelector('video');
const poster = document.querySelector('.poster');
function showControls() {
  poster.hidden = true;
  film.controls = true;
}
function watch() {
  showControls();
  film.focus({preventScroll:true});
  film.play().catch(showControls);
}
film.controls = false;
poster.hidden = false;
film.addEventListener('play', showControls);
film.addEventListener('ended', () => {
  film.controls = false;
  poster.hidden = false;
});
poster.addEventListener('click',watch);
document.querySelector('#watch-demo').addEventListener('click', event => {
  if (event.metaKey || event.ctrlKey || event.shiftKey || event.altKey) return;
  watch();
});

const photos = document.querySelector('#photos');
const paging = document.querySelector('.paging');
const [prev,next] = paging.children;
function syncArrows() {
  prev.disabled = photos.scrollLeft < 2;
  next.disabled = photos.scrollLeft + photos.clientWidth >= photos.scrollWidth - 2;
}
function advance(dir) {
  const step = photos.children[1].offsetLeft - photos.children[0].offsetLeft;
  photos.scrollBy({left:dir * step,behavior:reduce.matches ? 'instant' : 'smooth'});
}
prev.addEventListener('click',()=>advance(-1));
next.addEventListener('click',()=>advance(1));
photos.addEventListener('scroll',syncArrows,{passive:true});
window.addEventListener('resize',syncArrows);
paging.hidden = false;
document.body.classList.add('enhanced');
syncArrows();

// Project the wiring diagram's playable cells into the orthographic board render.
// Each new column or row steps along a fixed screen vector in the 1500 × 1410 image.
const model = document.querySelector('.model');
const image = model.querySelector('img');
const dark = Array.from(document.querySelectorAll('.dark-led circle'));
const lamps = document.createElement('div');
lamps.className = 'lights';
lamps.ariaHidden = 'true';
for (const {x,y} of document.querySelector('.strand').points) {
  if (dark.some(dot => dot.cx.baseVal.value === x && dot.cy.baseVal.value === y)) continue;
  const col = (x - 62) / 28;
  const row = (y - 40) / 28;
  const lamp = document.createElement('i');
  lamp.style.left = (137.03 + col * 70.375 + row * 41.585) / 15 + '%';
  lamp.style.top = (544.217 - col * 28.469 + row * 48.179) / 14.1 + '%';
  lamp.style.animationDelay = (col + row) * 45 + 'ms';
  lamps.append(lamp);
}
model.append(lamps);
function lightUp() {
  if (!reduce.matches) lamps.classList.add('lit');
}
lamps.lastElementChild.addEventListener('animationend', () => lamps.classList.remove('lit'));
if (image.complete) lightUp();
else image.addEventListener('load', lightUp, {once:true});
model.addEventListener('pointerenter',lightUp);
