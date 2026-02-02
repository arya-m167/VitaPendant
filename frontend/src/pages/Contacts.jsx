import React, { useState } from 'react'

export default function Contacts({ contacts, onAdd }) {
  const [name, setName] = useState('')
  const [phone, setPhone] = useState('')

  function submit(e) {
    e.preventDefault()
    if (!name || !phone) return
    
    // Add to backend database
    const backend = window.BACKEND_URL || 'http://localhost:8001'
    fetch(`${backend}/contacts?name=${encodeURIComponent(name)}&phone=${encodeURIComponent(phone)}`, {
      method: 'POST'
    })
      .then(res => res.json())
      .then(newContact => {
        onAdd(newContact)
        setName('')
        setPhone('')
      })
      .catch(err => {
        console.error('Failed to add contact', err)
        // Fallback to local add
        onAdd({ name, phone })
        setName('')
        setPhone('')
      })
  }

  function remove(i) {
    const contact = contacts[i]
    if (!contact || !contact.id) return
    
    // Delete from backend database
    const backend = window.BACKEND_URL || 'http://localhost:8001'
    fetch(`${backend}/contacts/${contact.id}`, { method: 'DELETE' })
      .then(() => {
        const list = [...contacts]
        list.splice(i, 1)
        localStorage.setItem('vita_contacts', JSON.stringify(list))
        window.location.reload()
      })
      .catch(err => {
        console.error('Failed to delete contact', err)
        // Fallback to local remove
        const list = [...contacts]
        list.splice(i, 1)
        localStorage.setItem('vita_contacts', JSON.stringify(list))
        window.location.reload()
      })
  }

  return (
    <div>
      <h2>Emergency Contacts</h2>
      <form onSubmit={submit} className="contact-form">
        <input placeholder="Name" value={name} onChange={e=>setName(e.target.value)} />
        <input placeholder="Phone (+123...)" value={phone} onChange={e=>setPhone(e.target.value)} />
        <button type="submit" className="pill-btn primary">Add</button>
      </form>

      <div className="contact-cards">
        {contacts.length === 0 && <div className="muted">No contacts yet</div>}
        {contacts.map((c, i) => (
          <div className="contact-card" key={i}>
            <div className="contact-name">{c.name}</div>
            <div className="contact-phone">{c.phone}</div>
            <div><button className="small pill-btn muted" onClick={()=>remove(i)}>Remove</button></div>
          </div>
        ))}
      </div>
    </div>
  )
}
