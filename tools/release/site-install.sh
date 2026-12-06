#!/bin/bash
# The file behind Dan's install line (https://danielsohel.com/dan/install.sh, a copy of this in the website's
# repository). It fetches the installer of the newest release and runs it, so the website never changes when Dan
# does: a release is published on GitHub and this line installs it.
#
#   curl -fsSL https://danielsohel.com/dan/install.sh | bash
#
# One function, called on the last line: a download cut short runs nothing.
set -euo pipefail

script="" # what was fetched; not a local of main, which is gone by the time the way out clears it

main() {
  local releases="${DAN_RELEASES:-https://github.com/SohelDaniel/dan/releases}"
  script=$(mktemp "${TMPDIR:-/tmp}/dan-installer.XXXXXX")
  trap 'rm -f "$script"' EXIT
  if ! curl --fail --location --silent --show-error --retry 3 --retry-delay 2 --connect-timeout 20 -o "$script" "$releases/latest/download/install.sh" 2>/dev/null; then
    printf '\nDan: the installer could not be downloaded. Check the connection and paste the line again.\nNothing on this Mac was changed. More help: https://danielsohel.com/dan\n' >&2
    exit 1
  fi
  if [ "$(head -n 1 "$script")" != '#!/bin/bash' ] || [ "$(tail -n 1 "$script")" != 'main "$@"' ]; then
    printf '\nDan: what came back is not the installer. Try again in a minute.\nNothing on this Mac was changed. More help: https://danielsohel.com/dan\n' >&2
    exit 1
  fi
  bash "$script" "$@"
}

main "$@"
