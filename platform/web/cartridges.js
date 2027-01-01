// The list of cartridges, shown after sign-in and before the World or a ROM loads.
// build.json describes the first cartridge itself, and any more in `others`.
export const cartridges = ({ others = [], ...first }) => [first, ...others.map((other) => ({ ...first, ...other }))];

// A build of one cartridge has nothing to choose. Agent consoles get the first without a screen.
export async function chooseCartridge({ build, ui, agent = false, storage }) {
  const list = cartridges(build);
  if (agent || list.length === 1) return list[0];
  const last = list.find(({ id }) => id === storage.read()) ?? list[0];
  const id = await ui.choice(list, last.id);
  storage.write(id);
  return list.find((cartridge) => cartridge.id === id);
}

// The cartridge this browser played last. Without storage the first one is selected.
export const lastCartridge = {
  read() {
    try { return localStorage.getItem('wizardgang-cartridge'); } catch { return null; }
  },
  write(id) {
    try { localStorage.setItem('wizardgang-cartridge', id); } catch {}
  },
};

// The list in index.html (#cartridges).
export function cartridgeScreen(root) {
  return {
    choice: (list, selected) => new Promise((resolve) => {
      const buttons = list.map(({ id, title, world }) => {
        const node = document.createElement('button');
        const place = document.createElement('small');
        place.textContent = world;
        node.append(title, place);
        node.dataset.cartridge = id;
        node.classList.toggle('primary', id === selected);
        node.onclick = () => {
          root.hidden = true;
          resolve(id);
        };
        return node;
      });
      root.querySelector('.stack').replaceChildren(...buttons);
      root.hidden = false;
      buttons.find((node) => node.dataset.cartridge === selected).focus();
    }),
  };
}
