# Device imagery

`lift-cutout.png` is a transparent cutout derived from the Logitech Lift screenshot supplied by the user on 2026-12-19 (`Screenshot 2026-12-19 124722.png`, shown as a Logi Options+ screenshot). ImageGen removed the UI/background and reconstructed a higher-resolution product cutout. It is not an untouched extraction of the original pixels. Logitech/product marks belong to their respective owners.

The image is embedded through `devices.qrc`; the installed application does not depend on a Downloads folder or a working directory. `MouseArt` uses a source rectangle around the product and positions the four Lift controls against that rectangle. Both mouse models now use separate product cutouts and source rectangles.


`mx-master-4-cutout.png` is derived from the user-supplied Options+ screenshot `Screenshot 2026-12-19 111127.png` on 2026-12-19. ImageGen removed labels, connectors, background and highlighting and reconstructed the small covered areas at higher resolution. This is a processed derivative, not a pixel-exact extraction. `devices.qrc` embeds it as `:/devices/mx-master-4.png`. Callouts follow the six supported button CIDs; the horizontal wheel is visible in the photo but is not exposed as an implemented remapping feature.

The supplied underside, scrolling, haptics and Actions Ring screenshots are references. They do not establish that those features have been implemented in this application.
