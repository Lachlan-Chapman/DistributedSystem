#!/usr/bin/env bash
#pls exit on any error -e, undefined var -u and pipeline failures -o
set -euo pipefail

#config paths
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)" #setting and storing the root dir
BUILD_DIR="${ROOT_DIR}/build"
BIN_DIR="${BUILD_DIR}/bin"

RUN_DIR="${ROOT_DIR}/var/run"
LOG_DIR="${ROOT_DIR}/var/log"
mkdir -p "${RUN_DIR}" "${LOG_DIR}" #dont error if they exist -p

#socket file creations
SOCKET_DIR="${ROOT_DIR}/var/run/sockets"
mkdir -p "${SOCKET_DIR}"
EXECUTOR_TO_PORTFOLIO_SOCK="${SOCKET_DIR}/executor_to_portfolio.sock"
ORDER_TO_EXECUTOR_SOCK="${SOCKET_DIR}/order_to_executor.sock"
RISK_TO_ORDER_SOCK="${SOCKET_DIR}/risk_to_order.sock"
STRATEGY_TO_RISK_SOCK="${SOCKET_DIR}/strategy_to_risk.sock"
MARKET_TO_STRATEGY_SOCK="${SOCKET_DIR}/market_to_strategy.sock"

#process information
PORTFOLIO_PID=""
EXECUTOR_PID=""
ORDER_PID=""
RISK_PID=""
STRATEGY_PID=""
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
	kill_process "market" "${MARKET_PID}"
	kill_process "strategy" "${STRATEGY_PID}"
	kill_process "risk" "${RISK_PID}"
	kill_process "order" "${ORDER_PID}"
	kill_process "executor" "${EXECUTOR_PID}"
	kill_process "portfolio" "${PORTFOLIO_PID}"
}

trap cleanup EXIT INT TERM #when the script exits or gets Ctrl+C (INT) OR termination (TERM) run clean up. So catch these signals and callback cleanup()

#run cmake
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" #simple configure the cmake project with the source dir -S and build dir -B
cmake --build "${BUILD_DIR}" #build binaries into the build dir

#START PIPELINE BACK TO FRONT
wait_for_process_startup() {
	#wait for strategy to start properly
	upstream_socket=$1
	for _ in {1..50}; do
		[[ -S "${upstream_socket}" ]] && break
		sleep 0.1
	done

	if [[ ! -S "${upstream_socket}" ]]; then
		echo "strategy did not create socket at ${upstream_socket}"
		exit 1
	fi
}
#PORTFOLIO START
rm -f "${EXECUTOR_TO_PORTFOLIO_SOCK}"

"${BIN_DIR}/portfolio" \
"${EXECUTOR_TO_PORTFOLIO_SOCK}" \
> "${LOG_DIR}/portfolio.log" 2>&1 &

PORTFOLIO_PID=$!
echo "${PORTFOLIO_PID}" > "${RUN_DIR}/portfolio.pid"

wait_for_process_startup "${EXECUTOR_TO_PORTFOLIO_SOCK}"

#EXECUTOR START
rm -f "${ORDER_TO_EXECUTOR_SOCK}"

"${BIN_DIR}/executor" \
"${ORDER_TO_EXECUTOR_SOCK}" \
"${EXECUTOR_TO_PORTFOLIO_SOCK}" \
> "${LOG_DIR}/executor.log" 2>&1 &

EXECUTOR_PID=$!
echo "${EXECUTOR_PID}" > "${RUN_DIR}/executor.pid"

wait_for_process_startup "${ORDER_TO_EXECUTOR_SOCK}"

#ORDER START
rm -f "${RISK_TO_ORDER_SOCK}"

"${BIN_DIR}/order" \
"${RISK_TO_ORDER_SOCK}" \
"${ORDER_TO_EXECUTOR_SOCK}" \
> "${LOG_DIR}/order.log" 2>&1 &

ORDER_PID=$!
echo "${ORDER_PID}" > "${RUN_DIR}/order.pid"

wait_for_process_startup "${RISK_TO_ORDER_SOCK}"

#RISK START
rm -f "${STRATEGY_TO_RISK_SOCK}"

"${BIN_DIR}/risk" \
"${STRATEGY_TO_RISK_SOCK}" \
"${RISK_TO_ORDER_SOCK}" \
> "${LOG_DIR}/risk.log" 2>&1 &

RISK_PID=$!
echo "${RISK_PID}" > "${RUN_DIR}/risk.pid"

wait_for_process_startup "${STRATEGY_TO_RISK_SOCK}"

#STRATEGY START
rm -f "${MARKET_TO_STRATEGY_SOCK}"

"${BIN_DIR}/strategy" \
"${MARKET_TO_STRATEGY_SOCK}" \
"${STRATEGY_TO_RISK_SOCK}" \
> "${LOG_DIR}/strategy.log" 2>&1 &

STRATEGY_PID=$!
echo "${STRATEGY_PID}" > "${RUN_DIR}/strategy.pid"

wait_for_process_startup "${MARKET_TO_STRATEGY_SOCK}"

#MARKET DATA START
CSV_PATH="${CSV_PATH:-${ROOT_DIR}/data/binance/BTCUSD-1m-2026-01.csv}"
SYMBOL="${SYMBOL:-BTCUSDT}"
SPEED="${SPEED:-0.0}"

"${BIN_DIR}/market" \
"${CSV_PATH}" \
"${MARKET_TO_STRATEGY_SOCK}" \
> "${LOG_DIR}/market.log" 2>&1 & 

MARKET_PID=$!
echo "${MARKET_PID}" > "${RUN_DIR}/market.pid"

#WAIT FOR PIPELINE TO FINISH
wait "${MARKET_PID}"
wait "${STRATEGY_PID}"
wait "${RISK_PID}"
wait "${ORDER_PID}"
wait "${EXECUTOR_PID}"
wait "${PORTFOLIO_PID}"
