ciphertext = """Onz ocxzg cw onz kqgxzwo whzaczw qsdjx onz Mzkclqz qjl akqwwcmczl cj onz
xzjew Hqjonzgq. Co cw sdwo gzadxjcwqpkz mdg cow lqgv izgocaqk wogchzw dj
gzllcwn-dgqjxz meg rcon q kcxnozg ejlzgwclz. Co cw qj qhzu hgzlqodg,
hgcsqgckt hgztcjx dj ejxekqozw wean qw lzzg qjl rckl pdqg."""

key = "qpalzmxncbvksjdhfgwoeiruty"
alphabet = "abcdefghijklmnopqrstuvwxyz"

# key[i] = cipher for alphabet[i], so cipher->plain mapping:
# if cipher char = key[i], plain = alphabet[i]
cipher_to_plain = {}
for i, k in enumerate(key):
    cipher_to_plain[k] = alphabet[i]
    cipher_to_plain[k.upper()] = alphabet[i].upper()

plaintext = ''
for c in ciphertext:
    if c.lower() in key:
        plaintext += cipher_to_plain.get(c, c)
    else:
        plaintext += c

print("Decrypted substitution cipher:")
print(plaintext)