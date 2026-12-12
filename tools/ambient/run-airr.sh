#!/bin/bash
# Submit one scoped bake, or fetch one completed job. Never starts an auth prompt.
set -euo pipefail
usage() { echo 'usage: run-airr.sh submit SNAPSHOT TASK trial|final | fetch TASK JOB_ID OUTPUT' >&2; exit 2; }
[[ $# == 4 ]] || usage
mode=$1
case "$mode" in
 submit)
  snapshot=$2; task=$3; stage=$4
  [[ -d $snapshot && $task =~ ^[A-Za-z0-9-]+$ ]] || usage
  case "$stage" in trial) final=0;; final) final=1;; *) usage;; esac
  tar -C "$snapshot" -cf - src tools/probes tools/ambient assets/pearl.map | \
    perl -e 'alarm shift; exec @ARGV or die "exec failed\n"' 30 airr-connect connect \
      "set -eu; d=\"\$SCRATCH/pearl-groundlight-$task\"; mkdir \"\$d\"; tar -xf - -C \"\$d\"; cd \"\$d\"; jid=\$(sbatch --parsable --export=ALL,GROUND_FINAL=$final,GROUND_OUTPUT=groundlight.pgl --output=groundlight-job.log tools/ambient/airr-job.sh); printf '%s\\n' \"\$jid\" | tee job.id"
  ;;
 fetch)
  task=$2; jid=$3; output=$4
  [[ $task =~ ^[A-Za-z0-9-]+$ && $jid =~ ^[0-9]+$ && $output == /Volumes/4TB/dev/assets/the-pearl-qatar/builds/ambient/* && $output == *.pgl && ! -e $output && ! -e ${output%.pgl}.log ]] || usage
  leaf=${output#/Volumes/4TB/dev/assets/the-pearl-qatar/builds/ambient/}
  [[ $leaf != */* && $leaf != .* ]] || usage
  status=$(perl -e 'alarm shift; exec @ARGV or die "exec failed\n"' 30 airr-connect connect "sacct -n -X -j $jid --format=State,ExitCode --parsable2" | tr -d '[:space:]')
  [[ $status == 'COMPLETED|0:0' ]] || { echo "job not successfully complete: $status" >&2; exit 1; }
  tmp="${TMPDIR:?}/groundlight-$task-$$.pgl"
  perl -e 'alarm shift; exec @ARGV or die "exec failed\n"' 120 airr-connect connect "cat \"\$SCRATCH/pearl-groundlight-$task/groundlight.pgl\"" > "$tmp"
  python3 "$(dirname "$0")/verify.py" "$tmp"
  log="${TMPDIR:?}/groundlight-$task-$$.log"
  perl -e 'alarm shift; exec @ARGV or die "exec failed\n"' 30 airr-connect connect "cat \"\$SCRATCH/pearl-groundlight-$task/groundlight-job.log\"" > "$log"
  cp "$tmp" "$output"
  cp "$log" "${output%.pgl}.log"
  echo "saved $output"
  ;;
 *) usage;;
esac
