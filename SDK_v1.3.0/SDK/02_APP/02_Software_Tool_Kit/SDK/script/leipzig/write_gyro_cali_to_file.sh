#!/bin/sh -ex
exec 1> gyro_calib_bias.txt

GYRO_PATH=/sys/bus/iio/devices/iio:device$1

echo "[Gyro_Calibration_Value]"

for i in x y z; do
	awk \
	-v i=${i} \
	-e '{ printf "in_anglvel_%s_st_cali = %s\n", i, $1 }' \
	${GYRO_PATH}/in_anglvel_${i}_st_calibbias
done

exec 1>&-
