async function sheetWithTransparency(url) {
  const img = new Image();
  img.src = url;
  await img.decode();
  const sheet = document.createElement('canvas');
  sheet.width = img.width;
  sheet.height = img.height;
  const ctx = sheet.getContext('2d', { willReadFrequently: true });
  ctx.drawImage(img, 0, 0);
  const pixels = ctx.getImageData(0, 0, img.width, img.height);
  const d = pixels.data;
  for (let i = 0; i < d.length; i += 4) {
    if (d[i] === d[0] && d[i + 1] === d[1] && d[i + 2] === d[2]) d[i + 3] = 0;
  }
  ctx.putImageData(pixels, 0, 0);
  return sheet;
}
const sprites = new Map();
export async function loadTrainers(trainers) {
  await Promise.all(trainers.map(async ({ graphicsId, file }) =>
    sprites.set(graphicsId, await sheetWithTransparency('/' + file))));
}

// The head of the trainer facing the viewer, on a 16 x 16 canvas: the top of the first frame.
export function drawFace(ctx, graphicsId) {
  const sheet = sprites.get(graphicsId);
  if (!sheet) return;
  const pixels = sheet.getContext('2d').getImageData(0, 0, 16, 32).data;
  const top = Math.floor(pixels.findIndex((v, i) => i % 4 === 3 && v) / 64);
  ctx.drawImage(sheet, 0, Math.min(16, top - 1), 16, 16, 0, 0, 16, 16);
}
