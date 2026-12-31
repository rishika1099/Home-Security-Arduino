// Inlines the sketch and simulator into index.html so it opens with a double click.
const fs = require('fs'), path = require('path');
const read = f => fs.readFileSync(path.join(__dirname, f), 'utf8');

const build = () => read('simulator/template.html')
  .replace('/*SKETCH*/', () => read('home_security.ino'))
  .replace('/*SIM*/', () => read('simulator/sim.js'));

if (require.main === module) fs.writeFileSync(path.join(__dirname, 'index.html'), build());
module.exports = { build };
