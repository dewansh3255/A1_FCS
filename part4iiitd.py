#!/usr/bin/env python3
"""
Part IV: Fetch subdomains of iiitd.ac.in using HackerTarget (crt.sh fallback)
and resolve private IP addresses.
"""
import urllib.request
import socket
import time

TARGET = "iiitd.edu.in"

def get_subdomains_hackertarget(domain):
    """Fetch subdomains from HackerTarget's stable API"""
    subdomains = set()
    try:
        url = f"https://api.hackertarget.com/hostsearch/?q={domain}"
        req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})
        
        with urllib.request.urlopen(req, timeout=15) as response:
            if response.status == 200:
                # HackerTarget returns simple CSV lines: subdomain,ip_address
                data = response.read().decode().splitlines()
                for line in data:
                    sub = line.split(',')[0].strip().lower()
                    if sub.endswith(domain):
                        subdomains.add(sub)
    except Exception as e:
        print(f"[API error] {e}")
    return subdomains

def resolve_ip(subdomain):
    """Try to resolve IP for a subdomain"""
    try:
        return socket.gethostbyname(subdomain)
    except:
        return None

def is_private_ip(ip):
    """Check if IP is private (RFC 1918)"""
    parts = ip.split('.')
    if len(parts) != 4:
        return False
    try:
        a, b = int(parts[0]), int(parts[1])
        if a == 10: return True
        if a == 172 and 16 <= b <= 31: return True
        if a == 192 and b == 168: return True
        if a == 169 and b == 254: return True 
    except:
        pass
    return False

if __name__ == "__main__":
    print(f"[*] Fetching subdomains for {TARGET} via HackerTarget...")
    subs = get_subdomains_hackertarget(TARGET)
    print(f"    Found {len(subs)} subdomains")

    print("\n[*] Resolving IPs...")
    results = []
    private_results = []
    
    for sub in sorted(subs):
        ip = resolve_ip(sub)
        if ip:
            priv = is_private_ip(ip)
            results.append((sub, ip, priv))
            if priv:
                private_results.append((sub, ip))
                print(f"  \033[91m[PRIVATE] {sub}: {ip}\033[0m")
            else:
                print(f"  [public]  {sub}: {ip}")
        time.sleep(0.1)

    print(f"\n[*] Summary: {len(results)} active domains resolved, {len(private_results)} private IPs")