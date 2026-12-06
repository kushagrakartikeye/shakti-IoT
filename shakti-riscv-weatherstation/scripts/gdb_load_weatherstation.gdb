# Start OpenOCD/your target server on localhost:3333 before running this file.
# Update the ELF path if your Shakti SDK checkout is not under /home/$USER.
set remotetimeout unlimited
target remote localhost:3333
file /home/$USER/shakti-sdk/software/examples/i2c_applns/weatherstation/output/weatherstation.shakti
load
continue
