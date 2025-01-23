import sardine as sa

def main():
    print("Hello from python-hello-world!")

    url = input("Enter spin lock URL: ")

    s_lock = sa.from_url(sa.sync.SpinLock, url)

    print("Spin lock open! Unlocking it now...")
    s_lock.unlock()

    print("Spin lock unlocked! Closing it now...")

if __name__ == "__main__":
    main()
