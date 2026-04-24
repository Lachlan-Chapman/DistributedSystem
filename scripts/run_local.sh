#!/usr/bin/env bash
#pls exit on any error -e, undefined var -u and pipeline failures -o
set -euo pipefail

#config paths
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)" #setting and storing the root dir
export ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)" #set root dir as env var for all processes
BUILD_DIR="${ROOT_DIR}/build"
BIN_DIR="${BUILD_DIR}/bin"

RUN_DIR="${ROOT_DIR}/var/run"
LOG_DIR="${ROOT_DIR}/var/log"
mkdir -p "${RUN_DIR}" "${LOG_DIR}" #dont error if they exist -p

#socket file creations
SOCKET_DIR="${RUN_DIR}/sockets"
mkdir -p "${SOCKET_DIR}"

#process information
DEBUG_PID=""
PORTFOLIO_PID=""
EXECUTOR_PID=""
ORDER_PID=""
RISK_PID=""
STRATEGY_PID=""
ANALYSIS_PID=""
MARKET_PID=""

kill_process() {
	local name="$1"
	local pid="$2"
	if [[ -n "${pid}" ]] && kill -0 "${pid}" 2>/dev/null; then
		echo "Stopping ${name} (${pid})"
		kill "${pid}" || true #try to kill the process || true makes it not error if the kill fails
	fi
	rm -f "${RUN_DIR}/${name}.pid"
}

cleanup() {
	#if market pid string is non empty and kill -0 doesnt work 2>/dev/null hides the error
	kill_process "debugger" "${DEBUG_PID}"
	kill_process "market" "${MARKET_PID}"
	kill_process "analysis" "${ANALYSIS_PID}"
	kill_process "risk" "${RISK_PID}"
	kill_process "strategy" "${STRATEGY_PID}"
	kill_process "order" "${ORDER_PID}"
	kill_process "executor" "${EXECUTOR_PID}"
	kill_process "portfolio" "${PORTFOLIO_PID}"
}

trap cleanup EXIT INT TERM #when the script exits or gets Ctrl+C (INT) OR termination (TERM) run clean up. So catch these signals and callback cleanup()

#run cmake
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" #simple configure the cmake project with the source dir -S and build dir -B
cmake --build "${BUILD_DIR}" #build binaries into the build dir

#START PIPELINE BACK TO FRONT
wait_for_socket() {
	local socket_path="$1"
	for _ in {1..50}; do
		[[ -S "${socket_path}" ]] && return 0
		sleep 0.1
	done

	echo "socket did not appear: ${socket_path}"
	exit 1
}


run_process() {
	name=$1
	pid_var=$2

	echo "Starting ${name}"

	"${BIN_DIR}/${name}" > "${LOG_DIR}/${name}.log" 2>&1 &
	pid=$!

	eval "$pid_var=$pid"
	echo "${pid}" > "${RUN_DIR}/${name}.pid"

	SOCKET="$("${BIN_DIR}/socket_paths" "${name}")"
	wait_for_socket "${SOCKET}"
	echo "Started ${name}"
}

#KILL ALL SOCKETS
rm -rf "${SOCKET_DIR}"/*


#DEBUG SERVER START
run_process "debugger" DEBUG_PID

#PORTFOLIO START
run_process "portfolio" PORTFOLIO_PID
SOCKET="$("${BIN_DIR}/socket_paths" "portfolio_rpc")"
wait_for_socket "${SOCKET}"

#EXECUTOR START
run_process "executor" EXECUTOR_PID

#ORDER START
run_process "order" ORDER_PID

#STRATEGY START
run_process "strategy" STRATEGY_PID

#RISK START
run_process "risk" RISK_PID

#ANALYSIS START
run_process "analysis" ANALYSIS_PID

#MARKET DATA START
echo "Starting market"
CSV_PATH="${CSV_PATH:-${ROOT_DIR}/data/binance/BTCUSD-test.csv}"
SYMBOL="${SYMBOL:-BTCUSDT}"
SPEED="${SPEED:-0.0}"

"${BIN_DIR}/market" \
"${CSV_PATH}" \
> "${LOG_DIR}/market.log" 2>&1 & 

MARKET_PID=$!
echo "${MARKET_PID}" > "${RUN_DIR}/market.pid"
echo "Started market"

#WAIT FOR PIPELINE TO FINISH
wait "${DEBUG_PID}"
wait "${MARKET_PID}"
wait "${ANALYSIS_PID}"
wait "${RISK_PID}"
wait "${ORDER_PID}"
wait "${EXECUTOR_PID}"
wait "${PORTFOLIO_PID}"
