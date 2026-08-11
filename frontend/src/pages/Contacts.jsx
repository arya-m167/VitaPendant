import React, { useState } from 'react'

export default function Contacts({ contacts, onAdd }) {
  const [name, setName] = useState('')
  const [phone, setPhone] = useState('')
  const [localContacts, setLocalContacts] = useState(contacts)
  const backend = 'http://localhost:8000'

  // Update local state when props change
  React.useEffect(() => {
    setLocalContacts(contacts)
  }, [contacts])

  function submit(e) {
    e.preventDefault()
    if (!name || !phone) return
    
    // Add to backend database
    fetch(`${backend}/contacts?name=${encodeURIComponent(name)}&phone=${encodeURIComponent(phone)}`, {
      method: 'POST'
    })
      .then(res => res.json())
      .then(newContact => {
        setLocalContacts(prev => [...prev, newContact])
        onAdd(newContact)
        setName('')
        setPhone('')
      })
      .catch(err => {
        console.error('Failed to add contact', err)
        alert('Failed to add contact: ' + err.message)
      })
  }

  function remove(i) {
    const contact = localContacts[i]
    if (!contact || !contact.id) {
      alert('Cannot remove contact: missing ID')
      return
    }
    
    // Delete from backend database
    fetch(`${backend}/contacts/${contact.id}`, { method: 'DELETE' })
      .then(res => {
        if (!res.ok) throw new Error('Delete failed')
        return res.json()
      })
      .then(() => {
        // Update local state
        setLocalContacts(prev => prev.filter((_, index) => index !== i))
        // Reload contacts from backend to ensure sync
        return fetch(`${backend}/contacts`)
      })
      .then(res => res.json())
      .then(updatedContacts => {
        setLocalContacts(updatedContacts)
      })
      .catch(err => {
        console.error('Failed to delete contact', err)
        alert('Failed to remove contact: ' + err.message)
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
        {localContacts.length === 0 && <div className="muted">No contacts yet</div>}
        {localContacts.map((c, i) => (
          <div className="contact-card" key={c.id || i}>
            <div className="contact-name">{c.name}</div>
            <div className="contact-phone">{c.phone}</div>
            <div><button className="small pill-btn muted" onClick={()=>remove(i)}>Remove</button></div>
          </div>
        ))}
      </div>
    </div>
  )
}
