#pragma once
// Embedded web UI: a single HTML page (inline CSS/JS) served by Drogon
// at GET /. The page calls the existing JSON API with fetch(); the API
// endpoints are unchanged. No external assets, so no static-file setup.
namespace webui {
inline const char* indexHtml() {
    return R"HTML(<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Inventory</title>
<style>*{box-sizing:border-box}body{font-family:system-ui,sans-serif;max-width:860px;margin:2rem auto;padding:0 1rem;color:#1a1a2e;background:#f7f7fa}h1{margin-bottom:.2rem}.sub{color:#555;margin-top:0}form,.card{background:#fff;border:1px solid #ddd;border-radius:10px;padding:1rem;margin:1rem 0}label{display:block;font-size:.85rem;font-weight:600;margin:.6rem 0 .2rem}input,textarea,select{width:100%;padding:.55rem;border:1px solid #bbb;border-radius:6px;font:inherit}button{background:#2456c8;color:#fff;border:0;border-radius:6px;padding:.55rem 1rem;cursor:pointer;margin:.6rem .4rem 0 0}button.secondary{background:#e8eaf2;color:#1a1a2e}button.danger{background:#b3261e}.row{display:flex;gap:.6rem;flex-wrap:wrap}.row>*{flex:1}.meta{color:#666;font-size:.85rem}#msg{min-height:1.2em;color:#2456c8}code{background:#eef;padding:.1rem .3rem;border-radius:4px}table{width:100%;border-collapse:collapse}td,th{padding:.45rem;border-bottom:1px solid #eee;text-align:left}</style></head><body><h1>Inventory</h1><p class="sub">Web UI over the JSON API at <code>/products</code>. Prices are stored as integer cents.</p>
<p id="msg" role="status"></p><form id="f"><div class="row"><label>SKU<input id="sku" required maxlength="64"></label>
<label>Name<input id="pname" required maxlength="200"></label></div>
<div class="row"><label>Price (cents)<input id="price" type="number" min="0" required></label>
<label>Stock<input id="stock" type="number" min="0" value="0" required></label></div>
<button type="submit">Add product</button></form>
<form id="filter"><label>Show only stock below<input id="below" type="number" min="0" placeholder="leave empty for all"></label>
<button type="submit">Filter</button></form>
<div class="card"><strong>Total inventory value:</strong> <span id="totalValue">-</span> cents</div><div id="list"></div><script>const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));const msg=t=>document.getElementById('msg').textContent=t;async function api(p,o){o=o||{};o.headers=Object.assign({},o.headers);const k=localStorage.getItem('appApiKey');if(k)o.headers['X-Api-Key']=k;const r=await fetch(p,o);if(r.status===401){const entered=prompt('API key required');if(entered){localStorage.setItem('appApiKey',entered);return api(p,o);}}const d=await r.json().catch(()=>({}));if(!r.ok)throw new Error(d.error||('HTTP '+r.status));return d;}async function load(){const q=below.value?('?below='+encodeURIComponent(below.value)):'';
const items=await api('/products'+q);const v=await api('/inventory/value');totalValue.textContent=v.total_value_cents;
list.innerHTML=items.length?`<div class="card"><table><tr><th>SKU</th><th>Name</th><th>Price (cents)</th><th>Stock</th><th>Adjust stock</th><th></th></tr>`+
items.map(p=>`<tr><td>${esc(p.sku)}</td><td>${esc(p.name)}</td><td>${p.price_cents}</td><td>${p.stock}</td>
<td><input type="number" id="d${p.id}" value="1" style="width:6rem"> <button class="secondary" onclick="adj(${p.id})">Apply delta</button></td>
<td><button class="danger" onclick="del(${p.id})">Delete</button></td></tr>`).join('')+'</table></div>':'<p>No products.</p>';}
window.adj=async id=>{try{await api('/products/'+id+'/adjust',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({delta:Number(document.getElementById('d'+id).value)})});msg('Stock updated');load();}catch(e){msg(e.message);}};
window.del=async id=>{try{await api('/products/'+id,{method:'DELETE'});msg('Deleted');load();}catch(e){msg(e.message);}};
f.onsubmit=async e=>{e.preventDefault();try{await api('/products',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({sku:sku.value,name:pname.value,price_cents:Number(price.value),stock:Number(stock.value)})});f.reset();stock.value=0;msg('Product added');load();}catch(err){msg(err.message);}};
filter.onsubmit=e=>{e.preventDefault();load().catch(err=>msg(err.message));};load().catch(e=>msg(e.message));</script></body></html>)HTML";
}
}  // namespace webui
