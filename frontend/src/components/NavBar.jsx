import React from 'react'
import { Link } from 'react-router-dom'

export default function NavBar() {
  return (
    <nav className="nav">
      <div className="brand">VitaPendant</div>
      <div className="links">
        <Link to="/register">Register</Link>
        <Link to="/">Dashboard</Link>
        <Link to="/contacts">Contacts</Link>
        <Link to="/history">History</Link>
      </div>
    </nav>
  )
}
