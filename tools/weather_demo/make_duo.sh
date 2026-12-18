set -eo pipefail
g++ -O3 -march=native -shared -fPIC duo.cpp -o duo.so
export OPENBLAS_NUM_THREADS=1
for i in 0 1 2 3; do
 python3 duo_movie.py $i | ffmpeg -y -v error -f rawvideo -pix_fmt rgb24 -s 1280x720 -r 24 -i - -c:v libx264 -threads 2 -preset veryfast -crf 16 -pix_fmt yuv420p part$i.mp4 &
done
wait
n=Dzikie-Ziemie-Pogoda-i-Siersc.mp4
printf 'file part%s.mp4\n' 0 1 2 3 > parts.txt
ffmpeg -v error -y -f concat -i parts.txt -i weather.wav -c:v copy -c:a aac -b:a 160k -movflags +faststart "$n"
ffprobe -v error -show_entries stream=codec_name,nb_frames,duration "$n"
ffmpeg -xerror -v error -y -i "$n" -f null - -vf "select='eq(n,10)+eq(n,116)+eq(n,311)+eq(n,423)+eq(n,497)+eq(n,569)',scale=360:-2,tile=2x3" -frames:v 1 finald.jpg
