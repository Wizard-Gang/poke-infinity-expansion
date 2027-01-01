// What a player does on the page, for the browser console and the checks that drive it.
const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

export async function setSpeed(page, speed) {
  const button = page.locator('#speed');
  if (!(await button.isVisible())) return; // the Plaza plays at 1x
  for (let i = 0; i < 4 && (await button.getAttribute('value')) !== String(speed); i++) await button.click({ timeout: 3000 });
}

// The game asks once the trainer who challenges has walked up, with NO selected.
export async function answerInvite(page, yes, timeout = 15000) {
  await page.locator('#game[data-invite]').waitFor({ timeout });
  await page.focus('#game');
  for (let i = 0; i < 40 && (await page.locator('#game[data-invite]').count()); i++) {
    for (const key of yes ? ['ArrowUp', 'KeyZ'] : ['KeyX']) await page.keyboard.press(key, { delay: 60 });
    await sleep(200);
  }
}
