#!/usr/bin/env bash
#pls exit on any error -e, undefined var -u and pipeline failures -o
set -euo pipefail


ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)" #setting and storing the root dir
BUILD_DIR="${ROOT_DIR}/build"
BIN_DIR="${BUILD_DIR}/bin"
RUN_DIR="${ROOT_DIR}/var/run"
LOG_DIR="${ROOT_DIR}/var/log"

SOCKET_PATH="${SOCKET_PATH:-/tmp/trading.sock}" #set default socket path unless caller overrides it
CSV_PATH="${CSV_PATH:-${ROOT_DIR}/data/binance/BTCUSD -1m-2026-01.csv}"
SYMBOL="${SYMBOL:-BTCUSDT}"
SPEED="${SPEED:-0.0}"

STRATEGY_PID=""
MARKET_PID=""

mkdir -p "${RUN_DIR}" "${LOG_DIR}" #dont error if they exist -p

cleanup() {
	#if market pid string is non empty and kill -0 doesnt work 2>/dev/null hides the error
	if [[ -n "${MARKET_PID}" ]] && kill -0 "${MARKET_PID}" 2>/dev/null; then
		kill "${MARKET_PID}" || true #try to kill the process || true makes it not error if the kill fails
	fi

	if [[ -n "${STRATEGY_PID}" ]] && kill -0 "${STRATEGY_PID}" 2>/dev/null; then
		kill "${STRATEGY_PID}" || true #try to kill the process || true makes it not error if the kill fails
	fi

	rm -f "${RUN_DIR}/strategy.pid" "${RUN_DIR}/market_data.pid" #remove if exists without complaint the pid files
	rm -f "${SOCKET_PATH}"
}

trap cleanup EXIT INT TERM #when the script exits or gets Ctrl+C (INT) OR termination (TERM) run clean up. So catch these signals and callback cleanup()

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" #simple configure the cmake project with the source dir -S and build dir -B
cmake --build "${BUILD_DIR}" #build binaries into the build dir

rm -f "${SOCKET_PATH}" #remove the socket file
"${BIN_DIR}/strategy" > "${LOG_DIR}/strategy.log" 2>&1 & 
#start the strat process and put stdout into the strategy log and 2>&1 also put stderr as the same place as stdout
#& runs the process in the background

STRATEGY_PID=$! #means assign the pid of the most recently created background process

echo "${STRATEGY_PID}" > "${RUN_DIR}/strategy.pid"

for _ in {1..50}; do #run 50 times
	if ! kill -0 "${STRATEGY_PID}" 2>/dev/null; then
		echo "strategy exited before becoming ready"
		exit 1
	fi

	[[ -S "${SOCKET_PATH}" ]] && break #check that the socket path exists and IS a socket, if that succeeds then break
	sleep 0.1 #wait a lil bit before rechecking
done

if [[ ! -S "${SOCKET_PATH}" ]]; then #if socket doesnt exists
	echo "strategy did not create socket at ${SOCKET_PATH}"
	exit 1 #exit with failure status as normal
fi

#multi line command making these var values available to the market_data process
SOCKET_PATH="${SOCKET_PATH}" \
CSV_PATH="${CSV_PATH}" \
SYMBOL="${SYMBOL}" \
SPEED="${SPEED}" \
"${BIN_DIR}/market_data" > "${LOG_DIR}/market_data.log" 2>&1 &

MARKET_PID=$!

echo "${MARKET_PID}" > "${RUN_DIR}/market_data.pid"

wait "${MARKET_PID}" #pause waiting for market to finish

wait "${STRATEGY_PID}"
