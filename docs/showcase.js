const film = document.getElementById('build-film');
const slot = document.querySelector('.ticket-slot');
const motion = window.matchMedia('(prefers-reduced-motion: reduce)');

function syncMotion() {
  const playing = !film.paused && !film.ended;
  document.body.classList.toggle('film-playing', playing);
  if (playing || motion.matches) {
    slot.classList.remove('issue-ticket');
  }
}

for (const event of ['play', 'pause', 'ended']) film.addEventListener(event, syncMotion);
motion.addEventListener('change', syncMotion);
syncMotion();

// Feed the first ticket once as its rail enters view.
if ('IntersectionObserver' in window) {
  const observer = new IntersectionObserver(entries => {
    if (!entries[0].isIntersecting) return;
    if (film.paused && !motion.matches) slot.classList.add('issue-ticket');
    observer.disconnect();
  }, { threshold: 0.55 });
  observer.observe(slot);
  slot.addEventListener('animationend', () => slot.classList.remove('issue-ticket'));
}

// The link still jumps to the native controls with JavaScript disabled.
document.getElementById('watch-demo').addEventListener('click', event => {
  if (event.defaultPrevented || event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
  // Let the link navigate first so fragment navigation does not take focus back.
  requestAnimationFrame(() => film.focus({preventScroll: true}));
  film.play().catch(() => film.focus({preventScroll: true}));
});
