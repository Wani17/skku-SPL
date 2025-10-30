# PA3: Reservation Server

## Overview
Implement a multi-client reservation system with a thread-pool server (`pa3_server`) and a client (`pa3_client`). Manage 256 seats with proper synchronization and one active user per client.

## Grade
93.98/100

## Objective
Implement reservation server that supports many clients.
- Server manages the reservation procedure for each client.
- Client manages a user's seat by sending a query to server, such as log in and out as user, and book seats.

## Tasks
- **Concurrency**
  - Use a thread pool sized by `NUM_CORES`
- **Users & Seats**
  - 256 seats total; enforce one active user per client and reject duplicate logins for the same user ID.
- **Synchronization**
  - Each seat is protected by at least one synchronization mechanism/variable.

## Compile and Run
Compile and build with Makefile
```bash
make
```

Run server
```bash
./bin/pa3_server [port]
```

Run client
```bash
./bin/pa3_client [ip_address] [port] <file>
```

### Actions
| Action ID | Action name | Description | Data field |
| --- | --- | --- | --- |
| 0 | Termination | Terminates the connection between the client and the server | 0 |
| 1 | Log in | Attempt to log in | Password |
| 2 | Book | Attempt to book a seat | Seat number |
| 3 | Confirm booking | Check the number of seats booked by the user | 0 or N/A |
| 4 | Cancel booking | Cancel the user’s booking if the user has booked a seat | Seat number |
| 5 | Log out | Log out | N/A (no data passed) |