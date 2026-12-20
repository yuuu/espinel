import "@fontsource-variable/jetbrains-mono"
import "$styles/index.css"
import "$styles/syntax-highlighting.css"

const root = document.documentElement

// The theme: the reader's choice, kept in localStorage (the <head> applies
// it before the first paint).
document.querySelector(".theme-toggle")?.addEventListener("click", () => {
  const theme = root.dataset.theme === "dark" ? "light" : "dark"
  root.dataset.theme = theme
  root.dataset.pfTheme = theme
  localStorage.setItem("theme", theme)
})

// The sidebar, a drawer on narrow screens.
const menu = document.querySelector(".menu-toggle")
menu?.addEventListener("click", () => {
  const open = root.classList.toggle("sidebar-open")
  menu.setAttribute("aria-expanded", String(open))
})
