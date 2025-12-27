const morseTable = {
  A: ".-", B: "-...", C: "-.-.", D: "-..",
  E: ".", F: "..-.", G: "--.", H: "....",
  I: "..", J: ".---", K: "-.-", L: ".-..",
  M: "--", N: "-.", O: "---", P: ".--.",
  Q: "--.-", R: ".-.", S: "...", T: "-",
  U: "..-", V: "...-", W: ".--", X: "-..-",
  Y: "-.--", Z: "--.."
};

const alphabetDiv = document.getElementById("alphabet");
const nameInput = document.getElementById("nameInput");
const morseInput = document.getElementById("morseInput");

const page1 = document.getElementById("page1");
const page2 = document.getElementById("page2");
const page3 = document.getElementById("page3");
const page4 = document.getElementById("page4");
const failPopup = document.getElementById("failPopup");

const p2Name = document.getElementById("p2Name");
const p2Code = document.getElementById("p2Code");
const p2InputMorse = document.getElementById("p2InputMorse");

const retryCount = document.getElementById("retryCount");
const finalCount = document.getElementById("finalCount");

let letters = [];
let currentIndex = 0;
let nameText = "";
let currentPage = 1;

let attempts = 0;
let inputLocked = false;
let ignoreInput = false;

let morseLetters = [];
let letterIndex = 0;
let symbolIndex = 0;

let port = null;
let reader = null;
let writer = null;

for (let i = 65; i <= 90; i++) {
  const d = document.createElement("div");
  d.className = "letter";
  d.textContent = String.fromCharCode(i);
  alphabetDiv.appendChild(d);
  letters.push(d);
}

function highlightByIndex(i) {
  letters.forEach(l => l.classList.remove("active"));
  letters[i].classList.add("active");
}
highlightByIndex(0);

function textToMorse(text) {
  return text.split("").map(c => morseTable[c]).join(" ");
}

function showPage(p) {
  [page1, page2, page3, page4, failPopup].forEach(x => x.classList.remove("active"));
  p.classList.add("active");
}

function sendToArduino(cmd) {
  if (writer) writer.write(new TextEncoder().encode(cmd + "\n"));
}

function goToPage2() {
  currentPage = 2;
  showPage(page2);
  p2Name.textContent = nameText;
  p2Code.textContent = textToMorse(nameText);
  morseLetters = nameText.split("").map(c => morseTable[c]);
  letterIndex = 0;
  symbolIndex = 0;
  p2InputMorse.value = "";
  sendToArduino("RESET_LED");
}

function showSuccessPage() {
  currentPage = 4;
  showPage(page4);
  sendToArduino("SUCCESS");

  const certURL =
    `${window.location.origin}/certificate.html?name=${encodeURIComponent(nameText)}`;

  const qrURL =
    `https://api.qrserver.com/v1/create-qr-code/?size=300x300&data=${encodeURIComponent(certURL)}`;

  document.getElementById("qrImage").src = qrURL;
}

function handleMorseInput(symbol) {
  const expected = morseLetters[letterIndex];
  if (!expected || expected[symbolIndex] !== symbol) {
    sendToArduino("WRONG");
    triggerFail();
    return;
  }

  sendToArduino("CORRECT");
  symbolIndex++;
  p2InputMorse.value += symbol;

  if (symbolIndex === expected.length) {
    letterIndex++;
    symbolIndex = 0;
    p2InputMorse.value += " ";
  }

  if (letterIndex === morseLetters.length) showSuccessPage();
}

function triggerFail() {
  inputLocked = true;
  attempts++;

  if (attempts >= 3) {
    showPage(page3);
    let c = 5;
    finalCount.textContent = c;
    const t = setInterval(() => {
      finalCount.textContent = --c;
      if (c === 0) location.reload();
    }, 1000);
    return;
  }

  showPage(failPopup);
  let c = 5;
  retryCount.textContent = c;
  const t = setInterval(() => {
    retryCount.textContent = --c;
    if (c === 0) {
      clearInterval(t);
      inputLocked = false;
      goToPage2();
    }
  }, 1000);
}

function handleCommand(cmd) {
  if (ignoreInput) return;

  if (currentPage === 1) {
    if (cmd === "LEFT") highlightByIndex(currentIndex = (currentIndex + 25) % 26);
    if (cmd === "RIGHT") highlightByIndex(currentIndex = (currentIndex + 1) % 26);
    if (cmd === "SELECT") {
      nameText += letters[currentIndex].textContent;
      nameInput.value = nameText;
      morseInput.value = textToMorse(nameText);
    }
    if (cmd === "NEXT" && nameText) goToPage2();
  }

  if (currentPage === 2 && !inputLocked) {
    if (cmd === "DOT") handleMorseInput(".");
    if (cmd === "DASH") handleMorseInput("-");
  }
}

window.onload = async () => {
  const ports = await navigator.serial.getPorts();
  port = ports[0] || await navigator.serial.requestPort();
  await port.open({ baudRate: 9600 });

  writer = port.writable.getWriter();

  const decoder = new TextDecoderStream();
  port.readable.pipeTo(decoder.writable);
  reader = decoder.readable.getReader();

  while (true) {
    const { value } = await reader.read();
    if (value) handleCommand(value.trim());
  }
};
