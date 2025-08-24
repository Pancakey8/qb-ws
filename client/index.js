const ws = new WebSocket("/ws");
const message = document.getElementById("message");
const messageForm = document.getElementById("message-form");
const chatbox = document.getElementById("chatbox");

ws.onopen = () => {
  messageForm.addEventListener("submit", (ev) => {
    ev.preventDefault();
    if (message.value.length > 0) {
      ws.send(message.value);
      message.value = "";
    }
  });
};

ws.onmessage = (event) => {
  const msg = event.data.split("|");
  const nameLen = parseInt(msg[0]);
  const username = decodeURI(msg[1].slice(0, nameLen));
  const textContents = msg[1].slice(nameLen);
  const messageHolder = document.createElement("div");
  messageHolder.className = "msg-holder";
  const name = document.createElement("b");
  name.innerText = username;
  const contents = document.createElement("p");
  contents.innerText = textContents;
  messageHolder.appendChild(name);
  messageHolder.appendChild(contents);
  chatbox.appendChild(messageHolder);
  chatbox.scrollTop = chatbox.scrollHeight;
};

