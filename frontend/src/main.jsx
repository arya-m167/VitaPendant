import React from 'react'
import { createRoot } from 'react-dom/client'
import { BrowserRouter } from 'react-router-dom'
import App from './App'
import './styles.css'

if ('serviceWorker' in navigator) {
	// Clear stale service workers that can break localhost assets.
	navigator.serviceWorker.getRegistrations().then(regs => {
		regs.forEach(reg => reg.unregister())
	})
}

createRoot(document.getElementById('root')).render(
	<BrowserRouter>
		<App />
	</BrowserRouter>
)
