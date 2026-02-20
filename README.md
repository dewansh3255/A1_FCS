# CSE 345/545: Foundations to Computer Security — Assignment 1

**Machine:** ubuntu@ubuntu | **Interface:** enp0s1 | **IP:** 192.168.64.2  
**Submission Date:** February 20, 2026

---

## Repository Structure

```
fcs_assignment1/
├── part2/
│   ├── passwd.c          # Q1: Registration & authentication with star masking
│   ├── passwd2.c         # Q4: Hardened against brute force
│   ├── brute.c           # Q2: Brute force attack
│   ├── users.db          # Generated: passwd.c user database
│   ├── users2.db         # Generated: passwd2.c user database
│   ├── attempts.db       # Generated: passwd2.c lockout tracking
│   └── unshadowed.txt    # Generated: John the Ripper input
├── part3/
│   ├── decrypt.py        # Q1: ROT13 cipher decryption
│   └── part3substitution.py  # Q2: Substitution cipher decryption
├── part4iiitd.py         # Part IV: Subdomain enumeration script
└── john_src/             # John the Ripper compiled from source
    └── run/
        └── john          # Compiled binary
```

---

## Part I — Snort IDS

**Rules file:** `/etc/snort/rules/local.rules`

```snort
alert tcp any any -> any 80 (msg:"Outbound TCP request to craigslist.org"; content:"Host: craigslist.org"; nocase; sid:1000001; rev:6;)
alert udp any any -> any 1194  (msg:"VPN - OpenVPN Traffic Detected";  sid:1000002; rev:1;)
alert udp any any -> any 51820 (msg:"VPN - WireGuard Traffic Detected"; sid:1000003; rev:1;)
```

**Run Snort:**
```bash
sudo snort -i enp0s1 -c /etc/snort/snort.conf -l /var/log/snort/ -A fast -k none -D
curl http://craigslist.org
sudo cat /var/log/snort/alert | grep -i craigslist
```

> `-k none` is required to disable checksum validation (VM NIC offloads checksums)

---

## Part II — Passwords

### Q1: passwd.c — Registration & Authentication
```bash
gcc -o passwd passwd.c
./passwd -r    # register a user
./passwd -a    # authenticate (shows * per character typed)
```
- Uses `termios` to disable ECHO during password entry
- Authentication shows star masking (`*` per character) [+5 bonus]

### Q2: brute.c — Brute Force Attack
```bash
gcc -o bruteforce brute.c
./bruteforce <username> <max_length>
# Example: ./bruteforce dewansh3255 4
```
- Tries all alphanumeric combinations (`a-z`, `0-9`) up to specified length
- Reads directly from `users.db`

### Q4: passwd2.c — Hardened Against Brute Force
```bash
gcc -o passwd2 passwd2.c
./passwd2 -r    # register (min 8-char password enforced)
./passwd2 -a    # authenticate
```
Anti-brute-force measures:
1. `sleep(1)` before each attempt — caps to ~1 guess/second
2. Account lockout after 5 consecutive failures for 30 seconds
3. Persistent attempt tracking in `attempts.db` (survives restarts)
4. Minimum 8-character password at registration
5. Auto-reset after lockout period

### Q5: John the Ripper
```bash
cd john_src/run
sudo ./unshadow /etc/passwd /etc/shadow > unshadowed.txt
./john unshadowed.txt
./john --show unshadowed.txt
```
- Compiled from source (jumbo build) — apt version too old for sha512crypt
- Cracked `ubuntu:ubuntu` instantly using single crack mode

---

## Part III — Cryptography

### Q1: ROT13 Decryption
```bash
cd part3
python3 decrypt.py
```
- Identifies ROT13 via frequency analysis (shift of 13)
- Detects and flags randomly appended ciphertext at end
- Security policy violated: **Integrity** (no MAC/signature to detect tampering)

### Q2: Substitution Cipher
```bash
python3 part3substitution.py
```
- Key: `qpalzmxncbvksjdhfgwoeiruty`
- Decryption: find cipher char index in key → that index = plaintext letter

---

## Part IV — Digital Certificates & Subdomains

### Tools Used
| Tool | Type | Purpose |
|------|------|---------|
| HackerTarget API | Passive | CSV of subdomain+IP pairs |
| crt.sh | Passive | Certificate Transparency logs |
| dnsdumpster.com | Active | DNS enumeration, 183 records found |

### Run the Script
```bash
python3 part4iiitd.py
```

### Results
- **51 subdomains** found, **38 resolved**, **8 private IPs** discovered
- Private IPs (RFC 1918, internal IIITD campus network only):

| Subdomain | Private IP |
|-----------|-----------|
| academics.iiitd.edu.in | 192.168.2.18 |
| cabservice.iiitd.edu.in | 192.168.1.154 |
| cloudlab.iiitd.edu.in | 192.168.3.54 |
| d4rkc0de.iiitd.edu.in | 192.168.1.27 |
| deepgraphh.ahujalab.iiitd.edu.in | 192.168.30.53 |
| evoage.ahujalab.iiitd.edu.in | 192.168.24.13 |
| metabokiller.ahujalab.iiitd.edu.in | 192.168.30.53 |
| odorify.ahujalab.iiitd.edu.in | 192.168.30.53 |

---

## Part V — Port Knocking

**Config:** `/etc/knockd.conf`  
**Sequence to open SSH:** `7000 → 8000 → 9000`  
**Sequence to close SSH:** `9000 → 8000 → 7000`

### Setup
```bash
# Set iptables rules
sudo iptables -P INPUT DROP
sudo iptables -A INPUT -i lo -j ACCEPT
sudo iptables -A INPUT -m state --state RELATED,ESTABLISHED -j ACCEPT
sudo iptables -A INPUT -p tcp --dport 7000 -j ACCEPT
sudo iptables -A INPUT -p tcp --dport 8000 -j ACCEPT
sudo iptables -A INPUT -p tcp --dport 9000 -j ACCEPT
sudo iptables -A INPUT -p tcp --dport 22 -j DROP

# Start knockd
sudo systemctl enable knockd
sudo systemctl start knockd
```

### Usage
```bash
# From client machine:
knock 192.168.64.2 7000 8000 9000   # open SSH
ssh ubuntu@192.168.64.2             # connect
knock 192.168.64.2 9000 8000 7000   # close SSH
```

> After rebooting, iptables rules are lost — re-run the setup commands above before testing.