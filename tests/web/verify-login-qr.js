'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const script = new vm.Script(fs.readFileSync(path.join(__dirname, '../../src/web/account/loginQrState.js'), 'utf8'));

function fixture(host) {
    let now = 1000;
    const el = (tagName = 'DIV', parentElement = null) => ({
        tagName, parentElement, offsetWidth: 160, offsetHeight: 160, innerText: '',
        style: {}, clicks: 0, click() { ++this.clicks; },
        addEventListener(type, callback) { this[type] = callback; }
    });
    const root = el(), box = el('DIV', root), refresh = el('DIV', box), sms = el('BUTTON', root);
    const qr = el(host === 'passport.douyu.com' ? 'CANVAS' : 'IMG', box);
    const selector = {
        'live.bilibili.com': '.bili-mini-scan-refresh div',
        'passport.douyu.com': '.qrcode-mask .js-qrcode-refresh'
    }[host];
    root.querySelector = key => key === selector ? refresh : null;
    root.querySelectorAll = key => key === 'img,canvas' ? [qr] : [];
    box.children = [qr, refresh];
    refresh.innerText = '二维码失效\n点击刷新';
    sms.innerText = '刷新';
    const challenge = el();
    challenge.style.display = 'none';
    const auth = host === 'live.bilibili.com'
        ? {querySelector: key => key === '.bili-mini-scan' ? root : null} : root;
    const context = vm.createContext({
        location: {origin: 'https://' + host}, window: {}, Date: {now: () => now},
        getComputedStyle: node => node.style,
        document: {
            querySelector: key => key === (host === 'passport.douyu.com' ? '.js-scancode-box' : '[data-cloud-auth]') ? auth : null,
            querySelectorAll: key => key.includes('.geetest_panel') ? [challenge] : [sms]
        }
    });
    return {root, box, qr, challenge, refresh, sms, advance(ms) { now += ms; },
        check(text, status) {
            root.innerText = text;
            assert.equal(script.runInContext(context), status, host + ' ' + text);
            assert.equal(sms.clicks, 0);
        }};
}

for (const [host, expiry] of [
    ['live.bilibili.com', '扫描二维码登录\n二维码已过期 请点击刷新'],
    ['passport.douyu.com', '斗鱼扫码登录 二维码已失效 点击刷新'],
    ['live.douyin.com', '扫码登录 二维码失效 点击刷新']
]) {
    const f = fixture(host);
    f.check('扫码登录', 'ready');
    f.qr.load();
    f.check('扫码登录', 'updated');
    f.check('用户未登录 短信验证码已过期', 'ready');
    f.check('扫码成功，请在手机确认登录 ' + expiry, 'scanned');
    f.challenge.style.display = 'block';
    f.check(expiry, 'verifying');
    f.challenge.style.display = 'none';
    f.root.style.opacity = '0';
    f.check(expiry, '');
    f.root.style.opacity = '1';
    f.refresh.style.visibility = 'hidden';
    f.check(expiry, 'expired');
    f.refresh.style.visibility = 'visible';
    assert.equal(f.refresh.clicks, 0);
    f.check(expiry, 'renewing');
    f.advance(7900);
    f.check(expiry, 'renewing');
    f.advance(101);
    f.check(expiry, 'expired');
    assert.equal(f.refresh.clicks, 1);
    f.qr.load();
    f.check('扫码登录', 'updated');
    f.check('扫码登录', 'ready');
    f.check(expiry, 'renewing');
    assert.equal(f.refresh.clicks, 2);
}
const other = fixture('live.douyin.com.example.org');
other.check('二维码失效 点击刷新', '');
assert.equal(other.refresh.clicks, 0);
const missing = fixture('live.douyin.com');
missing.box.children = [missing.qr];
missing.check('二维码失效 点击刷新', 'expired');
assert.equal(missing.refresh.clicks, 0);
// Douyu can replace the canvas without firing an image load event.
const fish = fixture('passport.douyu.com');
fish.check('斗鱼扫码登录', 'ready');
fish.check('二维码已失效 点击刷新', 'renewing');
fish.root.querySelectorAll = () => [];
fish.check('斗鱼扫码登录', '');
const nextCanvas = {...fish.qr};
fish.root.querySelectorAll = () => [nextCanvas];
fish.check('斗鱼扫码登录', 'updated');
fish.qr.load();
fish.check('斗鱼扫码登录', 'ready');
fish.check('二维码已失效 点击刷新', 'renewing');
assert.equal(fish.refresh.clicks, 2);
console.log('Login QR checks passed for Bilibili, Douyu and Douyin');
