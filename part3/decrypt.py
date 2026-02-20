import string

ciphertext = """ohgjungvernyylarrqgbgnyxgbhnobhgvfgursylvatfnhfntrvapvqragvqba’gguvaxv
gnyxrqgbhnobhgguvfohghernyylfubhyqxabjgungvnzfrpergylnsylvatfnhfntrabg
baylnzvnsylvatfnhfntrohgvnzgursylvatfnhfntrgunggbbxgurjnyxvatpurrfrohetr
efcvpxyrfgurlVfubhyqVerznxrVfrnfbaVavarVbsVtnzrVbsVguebarf"""

# ROT13
plaintext = ''
for c in ciphertext:
    if c.isalpha():
        if c.isupper():
            plaintext += chr((ord(c) - ord('A') + 13) % 26 + ord('A'))
        else:
            plaintext += chr((ord(c) - ord('a') + 13) % 26 + ord('a'))
    else:
        plaintext += c

print("DECRYPTED TEXT:")
print(plaintext)
print()

# The original plaintext - the random appended ciphertext
# Looking at the end: "VfubhyqVerznxrVfrnfbaVavarVbsVgnzrVbsVguebarf"
# Decoded: "IshouldIremakeIseasonInineIofIgameIofIthrones"
# That seems like random/different content added
# The main content ends at "burgers pickles they"
# "IshoulIremakeIseasonInineIofIgameIofIthrones" - clearly appended