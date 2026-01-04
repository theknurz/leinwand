#!/bin/bash

# crunches release and packs it with a handy script:
echo "Crunching binary.."
strip "${1}" 
echo "#!/bin/sh" >> /tmp/intro.$$
echo 'tail -n+3<"$0"|xz -d>/tmp/intro;chmod +x /tmp/intro;exec /tmp/intro' >> /tmp/intro.$$
xz -z9c "${1}" >> /tmp/intro.$$
rm "${1}"
mv /tmp/intro.$$ "${1}"
chmod +x "${1}"
