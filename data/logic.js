/* Copyright (C) 2025 Benjamín Ausensi */
let bits     = new Array(2).fill(0x00);
let interval = new Array(2).fill(1000);
let ticking  = new Array(2).fill(false);
let tick_fn  = new Array(2).fill({});

window.onload = () => {
  showSection(0);
  showSection(1);
};
function send_req(request) {
  var xhr = new XMLHttpRequest();
  xhr.open("GET", "/" + request, true);
  xhr.send();
  xhr.onreadystatechange = function() {
    if(xhr.readyState === 4 && xhr.status === 200) {
      return true;
    }
    return false;
  };
}
function showSection(ch) {
  const filter = Array.prototype.filter;
  const value    = document.getElementById('menu' + ch).value;
  const sections = document.querySelectorAll('.section');
  sections.forEach(s => {
    if(s.id.includes(ch)) {
      s.style.display = 'none'
    }
  });
  if (value) {
    document.getElementById(value + ch).style.display = 'block';
    if(value == "off") {
      onDisable(ch);
    }
  }
  
  for(let i = 0; i < 4; i++) {
    if(bits[ch] & (1 << i)) {
      document.getElementById(ch + "g" + i).classList.replace('off', 'on');
    }
    else {
      document.getElementById(ch + "g" + i).classList.replace('on', 'off');
    }
  }
}
function onDisable(ch) {
  bits[ch] = 0x00;
  ticking[ch]  = false;
  onCounterReset(ch);
}
function onIndepClick(ch, id) {
  bits[ch] ^= (1 << id);
  send_req("indep?ch=" + ch + "&mask=" + bits[ch]);
  showSection(ch);
}
function onCounterTrigger(ch) {
  if(!ticking[ch]) {
    tick_fn[ch] = setInterval(() => { onCounterTick(ch) }, interval[ch]);
    ticking[ch] = true;
  }
  else {
    clearInterval(tick_fn[ch]);
    ticking[ch] = false;
  }
}
function onCounterReset(ch) {
  clearInterval(tick_fn[ch]);
  ticking[ch] = false;
  bits[ch] = 0x00;
  send_req("indep?ch=" + ch + "&mask=" + bits[ch]);
  
  const counter = document.getElementById('display' + ch);
  counter.value = bits[ch];
}
function onCounterTick(ch) {
  if(!ticking[ch]) {
    return;
  }

  bits[ch]++; 
  bits[ch] &= 0x0F;
  send_req("indep?ch=" + ch + "&mask=" + bits[ch]);
  
  const counter = document.getElementById('display' + ch);
  counter.value = bits[ch];
  showSection(ch);
}
function onUpdateInterval(ch) {
  if(!ticking[ch]) {
    return;
  }

  const interval_v = document.getElementById('interval' + ch);
  interval[ch] = interval_v.value;
  clearInterval(tick_fn[ch]);
  tick_fn[ch] = setInterval(() => { onCounterTick(ch) }, interval[ch]);
}