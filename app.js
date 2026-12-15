let lastId = 0;

async function sendMsg(cipher) {
  await fetch("/api/send", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ sender: "web", cipher })
  });
}

async function poll() {
  const res = await fetch(`/api/messages?after=${lastId}`);
  if (!res.ok) return;
  const msgs = await res.json();

  for (const m of msgs) {
    lastId = Math.max(lastId, m.id);
    addMsg(decryptDemo(m.cipher, KEY), m.cipher, m.sender === "web" ? "mine" : "theirs");
  }
}

form.addEventListener("submit", async (e) => {
  e.preventDefault();
  const text = input.value.trim();
  if (!text) return;

  const enc = encryptDemo(text, KEY);
  input.value = "";
  await sendMsg(enc);
});

setInterval(poll, 1500);