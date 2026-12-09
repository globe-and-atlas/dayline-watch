var Clay = require('@rebble/clay');

function select(key, label, choices) {
  return {
    type: 'select', messageKey: key, label: label, defaultValue: '0',
    serializeValueAs: 'integer',
    options: choices.map(function (name, index) {
      return {label: name, value: String(index)};
    })
  };
}

function color(key, label, value) {
  return {type: 'color', messageKey: key, label: label, defaultValue: value};
}

var configuration = [
  select('LAYOUT', 'Layout', ['Single Line', 'Four Chapters', 'Day Rail']),
  select('DATE', 'Date', ['Off', 'YYYY-MM-DD', 'MM/DD/YYYY', 'DD/MM/YYYY']),
  {type: 'section', items: [
    {type: 'heading', defaultValue: 'Colors'},
    color('BACKGROUND', 'Background', '000000'),
    color('TEXT', 'Text', 'FFFFFF'),
    color('ELAPSED', 'Elapsed time', '55AAAA'),
    color('CURRENT', 'Current interval', 'FFAA00'),
    color('REMAINING', 'Time ahead', '555555'),
    {type: 'text', defaultValue: 'Black and white displays use fill patterns to show progress. Use the switch below to invert the display.'},
    {type: 'toggle', messageKey: 'INVERT', label: 'Invert black and white', defaultValue: false}
  ]},
  {type: 'submit', defaultValue: 'Save to watch'}
];

new Clay(configuration);
