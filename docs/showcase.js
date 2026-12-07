// The board and route are readable as a static figure.
const film = document.getElementById('build-film');
const plan = document.querySelector('.plan');
const trace = document.getElementById('trace');
const chef = plan.querySelector('.chef-dot');
const motion = window.matchMedia('(prefers-reduced-motion: reduce)');

function syncMotion() {
  const playing = !film.paused && !film.ended;
  document.body.classList.toggle('film-playing', playing);
  trace.hidden = motion.matches;
  trace.disabled = playing;
  if (playing || motion.matches) {
    plan.classList.remove('tracing');
    document.querySelector('.ticket-slot').classList.remove('issue-ticket');
  }
}

trace.addEventListener('click', () => {
  if (film.paused && !motion.matches) plan.classList.add('tracing');
});
chef.addEventListener('animationend', () => plan.classList.remove('tracing'));
for (const event of ['play', 'pause', 'ended']) film.addEventListener(event, syncMotion);
motion.addEventListener('change', syncMotion);
syncMotion();

// Feed the first ticket once as its rail enters view.
const slot = document.querySelector('.ticket-slot');
if ('IntersectionObserver' in window) {
  const observer = new IntersectionObserver(entries => {
    if (!entries[0].isIntersecting) return;
    if (film.paused && !motion.matches) slot.classList.add('issue-ticket');
    observer.disconnect();
  }, { threshold: 0.55 });
  observer.observe(slot);
  slot.addEventListener('animationend', () => slot.classList.remove('issue-ticket'));
}
