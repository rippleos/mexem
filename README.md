# mexem - MOSS Executor Manager

DAG-based node execution orchestrator for the MOSS middleware. Manages startup ordering, health monitoring, and safe cascading shutdown of interdependent nodes.

## Build

```bash
# Build dependencies first (mlog, mlaunch, msafety)
cd ../mlog && mkdir -p build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && make -j$(nproc)
cd ../../mlaunch && mkdir -p build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && make -j$(nproc)
cd ../../msafety && mkdir -p build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && make -j$(nproc)

# Build mexem
cd ../../mexem && mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

## CLI Usage

```bash
# Validate a config file
./mexem check ../config/moss_system.json

# Show dependency topology
./mexem topo ../config/moss_system.json

# Start all nodes
./mexem start ../config/moss_system.json

# View status
./mexem status

# Watch status (refreshes every 1s)
./mexem status --watch

# JSON output
./mexem status --json

# Single node operations
./mexem start-node perception
./mexem stop-node planning --no-cascade
./mexem restart-node localization

# Node details
./mexem info control

# Stop everything
./mexem stop
```

## Config Format

See `config/moss_system.json` for an example 6-node automotive perception system with dependency DAG:

```
sensor_driver ──┬──► perception ──► planning ──► control
                │                              ╱
can_gateway ────┴──► localization ────────────┘
```
