# Delivery dispatch system in C

A small Uber Eats-style dispatcher that runs entirely in the terminal. Orders come in, the central program prices them and offers them to every free courier, and the first courier to accept gets the job.

I built it for the Operating Systems course at ISEC in Coimbra, Portugal, during my Erasmus semester in 2026. The delivery part is mostly an excuse. The assignment was really about processes, pipes, signals and threads, using plain Linux system calls and no libraries on top.

## How it works

There are four programs. The names are Portuguese because the assignment required them.

| Program | What it does |
|---|---|
| `central` | Runs the show. Keeps all orders and couriers in memory and makes every decision. |
| `estafeta` | The courier's terminal. Shows new orders and sends what the courier types. |
| `gerador` | Sits in the background and sends a random order every few seconds. |
| `tarifador` | Works out the distance and price of an order. Started by `central`. |

```
gerador  ----- orders ------+
                            |
estafeta --- registration --+--> central FIFO --> central <== 2 pipes ==> tarifador
    ^                                               |
    +========= two FIFOs per courier ===============+
```

An order is only on offer for a limited time (30 seconds by default). If nobody takes it, it expires. If a courier quits in the middle of a delivery, the order goes back on offer with the time it had left. If the courier's process dies, the order is counted as lost.

## Running it

You need Linux, gcc and make.

```sh
git clone https://github.com/cernyj-dev/delivery-dispatch-system.git
cd delivery-dispatch-system
make
```

Open a few terminals in the project folder and run this in each of them:

```sh
export CENTRAL_PIPE=/tmp/central_pipe
```

Then start the central first, and the rest in any order:

```sh
./central          # terminal 1
./estafeta ana     # terminal 2
./estafeta rui     # terminal 3
./gerador 7        # terminal 4, goes to the background by itself
```

This is what Ana sees:

```
Registered as "ana". Commands: accept <id> | delivered | status | earnings | quit
New request 7001: portagem -> terminal_norte, 7.9 kg | value: 9.41 EUR | 30 s left to accept
accept 7001
Central: [Success] Request 7001 is yours: portagem -> terminal_norte, 7.9 kg | value: 9.41 EUR. Type "delivered" when done
```

And Rui, who was a moment too slow:

```
accept 7001
Central: [Error] Request 7001 was already taken by another courier
```

Type `shutdown` in the central to stop everything. The couriers are told to leave, and the generator exits the next time it tries to send an order.

### Commands

- Central: `requests`, `couriers`, `stats`, `window <seconds>`, `request <from> <to> <kg>` (only asks for a price), `shutdown`
- Courier: `accept <id>`, `delivered`, `status`, `earnings`, `quit`

### Settings

| Setting | Default | Meaning |
|---|---|---|
| `CENTRAL_PIPE` | none, required | Path of the central's FIFO |
| `PRAZOACEITA` or `-p` | 30 | Seconds an order stays on offer |
| `MAXESTAFETAS` or `-m` | 10 | How many couriers can connect (20 at most) |
| `INTMIN`, `INTMAX` | 2, 10 | Shortest and longest gap between generated orders, in seconds |
| `BINDIR` | `.` | Folder where `tarifador` lives |

## The interesting parts

**No `select` or `poll`.** The assignment banned both, so everything that can block has its own thread: one for the central FIFO, one for each courier, one for the timer, and the main thread for the keyboard.

**Two couriers accepting at once.** Checking that an order is free and assigning it happen under the same mutex, so there is always exactly one winner. The tests throw eight couriers at one order to make sure.

**Expiring orders without polling.** One thread sleeps on a condition variable until the nearest deadline. It gets woken early whenever a deadline changes.

**Noticing dead couriers.** When a process dies, the kernel closes its end of the pipe and the central reads EOF. That works even after `kill -9`, with no heartbeat messages.

**Shutting down cleanly.** Threads blocked in `read` or `open` have to be woken with a signal, and everything has to stop in the right order so that no zombie processes or stray FIFOs are left behind.

One bug worth remembering: the first version of the FIFO reader held the lock while waiting in `read`, which froze the whole system until the next order arrived.

The [full report](docs/report.md) goes through the design, the alternatives I considered and the other bugs.

## Tests

```sh
make test
```

This runs 210 checks against the real programs, including races, killed processes and every way of shutting down. It takes about a minute and a half. Don't have another central running from the same folder at the time.

## Known issues

- If the central is killed with `kill -9`, it leaves `central.lock` behind and won't start again until you delete it (`make clean` does that).
- A courier suspended with Ctrl+Z still counts as connected, since its pipes stay open.

## Credits

The original `tarifador` was a compiled program supplied with the course, so it isn't included. The one in `src/` is a simple replacement with made-up prices.

I used Claude as a tutor and code reviewer. It also wrote the test script and some pieces of the code. The report lists which ones.
