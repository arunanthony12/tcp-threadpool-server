"""
TCP ThreadPool Server — Multi-Client Stress Test
Tests concurrent connections to validate thread pool
"""

import socket
import threading
import time
import sys

# Single client worker
def client_worker(client_id: int,
                  host: str,
                  port: int,
                  num_messages: int,
                  results: list):
    
    success_count = 0
    fail_count    = 0

    try:
        with socket.socket(socket.AF_INET,
                          socket.SOCK_STREAM) as s:
            
            # Connect to server
            s.connect((host, port))
            s.settimeout(5.0)  # 5 second timeout

            print(f"[Client-{client_id:02d}] Connected")

            for i in range(num_messages):
                # Build message
                msg = f"Client-{client_id:02d} " \
                      f"Message-{i+1}\n"

                # Send message
                s.sendall(msg.encode())

                # Wait for echo response
                response = s.recv(1024).decode()

                print(f"[Client-{client_id:02d}]"
                      f" Recv: {response.strip()}")

                success_count += 1
                time.sleep(0.05)  # small delay

    except ConnectionRefusedError:
        print(f"[Client-{client_id:02d}]"
              f" ERROR: Connection refused."
              f" Is server running?")
        fail_count += 1

    except socket.timeout:
        print(f"[Client-{client_id:02d}]"
              f" ERROR: Timeout")
        fail_count += 1

    except Exception as e:
        print(f"[Client-{client_id:02d}]"
              f" ERROR: {e}")
        fail_count += 1

    finally:
        results[client_id] = {
            "success": success_count,
            "fail"   : fail_count
        }
        print(f"[Client-{client_id:02d}] Done —"
              f" Sent: {success_count}"
              f" Failed: {fail_count}")

# Stress test — launch N clients
# simultaneously
def stress_test(host        = "127.0.0.1",
                port        = 8080,
                num_clients = 10,
                msgs_each   = 5):

    print("--------------------------------")
    print(f"  TCP Server Stress Test")
    print(f"  Clients  : {num_clients}")
    print(f"  Messages : {msgs_each} per client")
    print(f"  Total    : {num_clients * msgs_each}")
    print("--------------------------------")

    # Shared results list
    results = [None] * num_clients
    threads = []

    # Create all client threads
    for i in range(num_clients):
        t = threading.Thread(
            target=client_worker,
            args=(i, host, port,
                  msgs_each, results)
        )
        threads.append(t)

    # Launch ALL simultaneously
    start_time = time.time()
    for t in threads:
        t.start()

    # Wait for ALL to finish
    for t in threads:
        t.join()

    elapsed = time.time() - start_time

    # ── Print summary ──
    total_success = sum(r["success"]
                        for r in results
                        if r is not None)
    total_fail    = sum(r["fail"]
                        for r in results
                        if r is not None)

    print("\n-------------------------------")
    print(f"  Test Complete")
    print(f"  Time     : {elapsed:.2f}s")
    print(f"  Success  : {total_success}")
    print(f"  Failed   : {total_fail}")
    print(f"  Result   : "
          f"{'✅ PASSED' if total_fail == 0 else '❌ FAILED'}")
    print("----------------------------------")

# Entry point
if __name__ == "__main__":
    host        = "127.0.0.1"
    port        = 8080
    num_clients = 10
    msgs_each   = 5

    # Optional command line args
    if len(sys.argv) >= 2: port        = int(sys.argv[1])
    if len(sys.argv) >= 3: num_clients = int(sys.argv[2])
    if len(sys.argv) >= 4: msgs_each   = int(sys.argv[3])

    stress_test(host, port, num_clients, msgs_each)