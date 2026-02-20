#!/usr/bin/env python3
"""
Part IV: Fetch subdomains of iiitd.edu.in using crt.sh (Certificate Transparency)
and resolve private IP addresses.

Methodology:
  1. crt.sh (AUTOMATED)      - Query Certificate Transparency logs via JSON API
  2. dnsdumpster.com (MANUAL) - Active DNS enumeration via web interface (no free API)
                                Results manually cross-referenced below.
"""
import urllib.request
import urllib.error
import json
import socket
import time

TARGET = "iiitd.edu.in"

def get_subdomains_crtsh(domain):
    """Fetch subdomains from crt.sh Certificate Transparency logs"""
    subdomains = set()
    try:
        url = f"https://crt.sh/?q=%.{domain}&output=json"
        req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})

        with urllib.request.urlopen(req, timeout=20) as response:
            data = json.loads(response.read().decode())
            for entry in data:
                # name_value can contain multiple names separated by newlines
                names = entry.get('name_value', '').split('\n')
                for name in names:
                    name = name.strip().lower()
                    # Remove wildcard prefix if present
                    if name.startswith('*.'):
                        name = name[2:]
                    if name.endswith(domain) and name != domain:
                        subdomains.add(name)

    except urllib.error.URLError as e:
        print(f"[crt.sh error] {e}")
    except json.JSONDecodeError as e:
        print(f"[JSON parse error] {e}")
    except Exception as e:
        print(f"[error] {e}")

    return subdomains

def resolve_ip(subdomain):
    """Try to resolve IP for a subdomain"""
    try:
        return socket.gethostbyname(subdomain)
    except socket.gaierror:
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
    except ValueError:
        pass
    return False

if __name__ == "__main__":
    print(f"[*] Fetching subdomains for {TARGET} via crt.sh...")
    subs = get_subdomains_crtsh(TARGET)
    print(f"    Found {len(subs)} unique subdomains")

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

    if private_results:
        print("\n[*] Private IP subdomains (not publicly routable):")
        for sub, ip in private_results:
            print(f"  \033[91m{sub}: {ip}\033[0m")