#!/usr/bin/env bash
set -euo pipefail
repo_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
image_name="${PINTOS_IMAGE:-cse421-fall2026-pintos}"
submission_dir="$repo_root/assignments/pa2/submissions"
mkdir -p "$submission_dir"
docker run --rm --platform linux/amd64 \
  --mount "type=bind,source=$repo_root/assignments/pa2/pintos,target=/home/pintos" \
  --mount "type=bind,source=$submission_dir,target=/submission" \
  --workdir /home/pintos "$image_name" bash -c '
set -euo pipefail
make -C src clean
leftovers="$(find src \
  \( -type d \( -name build -o -name .git -o -name __pycache__ \) \) -o \
  \( -type f \( -name "*.o" -o -name "*.d" -o -name "*.output" \
    -o -name "*.result" -o -name "*.errors" -o -name "*.pyc" \
    -o -name "*.swp" -o -name "*.tmp" -o -name "*~" \
    -o -name bochsout.txt -o -name bochsrc.txt \) \))"
if test -n "$leftovers"; then
  printf "Generated files remain:\n%s\n" "$leftovers" >&2
  exit 1
fi
archive_tmp="$(mktemp /submission/.pa2.tar.gz.XXXXXX)"
trap '\''rm -f "$archive_tmp"'\'' EXIT
tar --exclude=.DS_Store --exclude="._*" -czf "$archive_tmp" src/
tar -tzf "$archive_tmp" >/dev/null
chmod 644 "$archive_tmp"
mv "$archive_tmp" /submission/pa2.tar.gz
cd /submission
sha256sum pa2.tar.gz > SHA256SUMS
sha256sum -c SHA256SUMS
'
printf '%s\n' "Submission package: $submission_dir/pa2.tar.gz"
