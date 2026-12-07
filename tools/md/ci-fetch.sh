#!/bin/sh
# CI: fetch the assets bundle from the private storage repository with the read-only deploy key
# (MD_ASSETS_DEPLOY_KEY), trusting only the SSH host keys GitHub publishes (api.github.com/meta,
# over HTTPS), then unpack it (tools/md/ci-assets.sh, with MD_ASSETS_AGE_KEY). The key is written
# to the runner's temporary folder with mode 600 and deleted at once. Savage Empire's
# tools/se/ci-fetch.sh.
#
#     MD_ASSETS_DEPLOY_KEY=... MD_ASSETS_AGE_KEY=... sh tools/md/ci-fetch.sh
set -e
REPO=${MD_ASSETS_REPO:-KarlClinckspoor/u6port_testing}
FILE=${MD_ASSETS_FILE:-md-ci-assets.tar.gz.age}
[ -n "$MD_ASSETS_DEPLOY_KEY" ] || { echo "ci-fetch: MD_ASSETS_DEPLOY_KEY is not set"; exit 2; }
T=${RUNNER_TEMP:-$(mktemp -d)}
! command -v cygpath >/dev/null || T=$(cygpath -u "$T")    # Windows (Git Bash): ssh takes /d/a/_temp
PY=$(command -v python3 || command -v python)
key="$T/md-deploy-key"
hosts="$T/md-known-hosts"
umask 077
printf '%s\n' "$MD_ASSETS_DEPLOY_KEY" > "$key"
# with the job's token when there is one (GITHUB_TOKEN): an anonymous request shares the runner
# IP's rate limit, which the macOS runners exhaust
meta="$T/md-meta.json"
for try in 1 2 3 4 5; do
	if [ -n "$GITHUB_TOKEN" ]; then
		curl -fsSL -H "Authorization: Bearer $GITHUB_TOKEN" https://api.github.com/meta -o "$meta" && break
	else
		curl -fsSL https://api.github.com/meta -o "$meta" && break
	fi
	echo "ci-fetch: api.github.com/meta failed (try $try)"; sleep $((try * 5))
done
"$PY" -c "import json,sys; [print('github.com', k) for k in json.load(open(sys.argv[1]))['ssh_keys']]" "$meta" > "$hosts" \
	|| { echo "ci-fetch: no SSH host keys from api.github.com/meta"; rm -f "$key"; exit 1; }
rm -rf "$T/md-assets"
GIT_SSH_COMMAND="ssh -i $key -o IdentitiesOnly=yes -o UserKnownHostsFile=$hosts -o StrictHostKeyChecking=yes" \
	git clone -q --depth 1 "git@github.com:$REPO.git" "$T/md-assets" || { rm -f "$key"; exit 1; }
rm -f "$key"
sh "$(dirname "$0")/ci-assets.sh" "$T/md-assets/$FILE"
rm -rf "$T/md-assets"
