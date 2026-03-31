### Mono repo with multiple independent services
/build # generated, NOT COMMITED
/configs
	/system.yaml # the pipeline wiring
/data
	/sample.csv
/proto # all the .proto files (schema defined here)
/src
	/libs # for any shared libraries later
	/core
		/events # message definitions (will map to protobuf)
		/types # shared enums, IDs
		/utils # helpers
	/scripts
		launch.py # the starter of the suite
	/services
		/market_data
		/strategy
		/risk
		/execution
		/portfolio
		/reporting
/tests
CMakeLists.txt