## Generate a private key using OpenSSL
``` shell
openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:prime256v1 -out device.key
```
- genpkey: Generate a private key.
- -algorithm EC: Specifies the algorithm to use, in this case, Elliptic Curve (EC).
- -pkeyopt ec_paramgen_curve:prime256v1: Specifies the curve to use for key generation, in this case, prime256v1.
- -out device.key: Specifies the output file for the generated private key.

PEM - Privacy-Enhanced Mail (PEM)

SPKI - SubjectPublicKeyInfo (SPKI) is a standard format for storing public key information, including the algorithm and parameters used to generate the key.

SPKI SHA-1/SHA-256 Fingerprint - Literally just a hash (SHA-1 or SHA-256) computed over the raw binary (DER) bytes of device.pub. Instead of comparing or pinning a whole multi-line PEM block, tools use that short fixed-length digest as a unique ID for the public key (SHA-256 is the modern standard; SHA-1 is legacy).

SPKI SHA-1 Fingerprint:
``` shell
openssl pkey -in device.key -pubout -outform DER | openssl dgst -sha1
SHA1(stdin)= 693171ed3c372129d1b3f03d3501f3a069360eb2
```

SPKI SHA-256 Fingerprint:
``` shell 
openssl pkey -in device.key -pubout -outform DER | openssl dgst -sha256
SHA2-256(stdin)= 019f0c20706758f560df44a9a81d28acf86a6c5ff5a7e3d0c017300fe9d974c1
```


## Translate the file into human-readable form
``` shell
openssl pkey -in device.key -text -noout
```
- pkey: Display the private key information.
- -in device.key: Specifies the input file containing the private key.
- -text: Displays the key in a human-readable format.
- -noout: Skip printing the -----BEGIN PRIVATE KEY----- Base64 block again so the output stays clean.

ECDH - Elliptic Curve Diffie-Hellman (ECDH) is a key exchange protocol that allows two parties to establish a shared secret over an insecure channel using elliptic curve cryptography.

ECDSA - Elliptic Curve Digital Signature Algorithm (ECDSA) is a cryptographic algorithm used for digital signatures based on elliptic curve cryptography.

## Save the Public Key to its own file
``` shell
openssl pkey -in device.key -pubout -out device.pub
```
- pkey: Display the private key information.
- -in device.key: Specifies the input file containing the private key.
- -pubout: Extracts the public key from the private key.
- -out device.pub: Specifies the output file for the extracted public key.

.pub -  is just a naming convention standing for "public key"

## Convert the public key to OpenSSH format
``` shell
ssh-keygen -i -m PKCS8 -f device.pub
```
- ssh-keygen: A tool for generating and managing SSH keys.
- -i: Import a key from a different format.
- -m PKCS8: Specifies the input format as PKCS#8, which is a standard syntax for storing private key information.
- -f device.pub: Specifies the input file containing the public key to be converted.
- Output:
```shell 
ecdsa-sha2-nistp256 AAAAE2VjZHNhLXNoYTItbmlzdHAyNTYAAAAIbmlzdHAyNTYAAABBBAH8BnDseWQ9YA9gYTsIPRw28hHqdLG7PK4yOiuYnIMxdOZr2IkHTgRLW8bdkbkujRHLZjeOCKq15V2jT7ge4Z8=
```
- ouput converted to Hexadecimal format(104 bytes):
```
0000001365636473612d736861322d6e69737470323536000000086e69737470323536000000410401fc0670ec79643d600f60613b083d1c36f211ea74b1bb3cae323a2b989c833174e66bd889074e044b5bc6dd91b92e8d11cb66378e08aab5e55da34fb81ee19f
```
- where:
    - 00000013 = 00:00:00:13 = 19 bytes of the key type string "ecdsa-sha2-nistp256"
    - 65636473612d736861322d6e69737470323536 = "ecdsa-sha2-nistp256" in ASCII
    - 00000008 = 00:00:00:08 = 8 bytes
    - 6e69737470323536 = "nistp256" in ASCII
    - 00000041 = 00:00:00:41 = 65 bytes of the public key
    - 041fc0670ec79643d600f60613b083d1c36f211ea74b1bb3cae323a2b989c833174e66bd889074e044b5bc6dd91b92e8d11cb66378e08aab5e55da34fb81ee19f = the public key in hexadecimal format

## Create a tiny message and sign it with device.key
``` shell
openssl dgst -sha256 -sign device.key -out msg.sig msg.txt
```
- dgst: Sub-command for "digest" (hashing and signing files)
- sha256: Specifies the hashing algorithm to use (SHA-256). First crunch `msg.txt` down into a 32-byte SHA-256 fingerprint
- sign device.key: Run ECDSA math using your Private Key on that fingerprint to produce a digital signature
- out msg.sig: Save the raw binary signature (~70–72 bytes) into msg.sig
- msg.txt: The input file containing the message to be signed
- Output: hexdump of msg.sig
``` shell
00000000  30 46 02 21 00 88 c3 60  4a ad 59 35 41 13 a5 db  |0F.!...`J.Y5A...|
00000010  26 8a 6d 2c 92 3c 76 ab  ba ff 12 49 80 df 5e 33  |&.m,.<v....I..^3|
00000020  f3 27 ec a6 f1 02 21 00  bd 3f 05 dd 11 91 91 4f  |.'....!..?.....O|
00000030  6d 99 cc 28 17 12 28 00  b0 4e 4c 64 65 cb 87 81  |m..(..(..NLde...|
00000040  48 83 dd 1a ef 38 7d 79                           |H....8}y|
00000048
```
- View the decoded r and s integers cleanly
``` shell
openssl asn1parse -inform DER -in msg.sig
0:d=0  hl=2 l=  70 cons: SEQUENCE
2:d=1  hl=2 l=  33 prim: INTEGER  :88C3604AAD59354113A5DB268A6D2C923C76ABBAFF124980DF5E33F327ECA6F1
37:d=1  hl=2 l=  33 prim: INTEGER :BD3F05DD1191914F6D99CC2817122800B04E4C6465CB87814883DD1AEF387D79
```
- where: 72 byte signature breaks down into two 33-byte integers, r and s, which are the ECDSA signature components.
    - 30 = ASN.1 SEQUENCE tag
    - 46 = length of the SEQUENCE (70 bytes)
    - First Signature Component (r):
        - 02 = ASN.1 INTEGER tag
        - 21 = length of the INTEGER (33 bytes)
        - 88C3604AAD59354113A5DB268A6D2C923C76ABBAFF124980DF5E33F327ECA6F1 = r value in hexadecimal
        - 61859747165897083537582280498872378038847017426299238337745008370787363366641 = r value in decimal
    - Second Signature Component (s):
        - 02 = ASN.1 INTEGER tag
        - 21 = length of the INTEGER (33 bytes)
        - BD3F05DD1191914F6D99CC2817122800B04E4C6465CB87814883DD1AEF387D79 = s value in hexadecimal
        - 85598480216048525011595569451645202363144044401192441311642045851838616993145 = s value in decimal

## Verify that msg.txt was signed by device.key using only device.pub
``` shell
openssl dgst -sha256 -verify device.pub -signature msg.sig msg.txt
Verified OK
```
- verify device.pub: Check the signature using only the Public Key (notice device.key is never touched here)
- signature msg.sig: Hand OpenSSL the signature stamp to check
- msg.txt: OpenSSL re-hashes msg.txt with SHA-256 and checks whether msg.sig mathematically matches both that hash and device.pub

## Break it on purpose
change msg.txt to something else, then run the verify command again:
``` shell
openssl dgst -sha256 -verify device.pub -signature msg.sig msg.txt
Verification failure
40C7612645740000:error:030000EA:digital envelope routines:EVP_DigestVerifyFinal:provider signature failure:../crypto/evp/m_sigver.c:701:ECDSA digest_verify_final
```

## Elliptic Curve Key generation

## ECDSA prerequisites
Locking your private key $ k $ inside a math equation alongside a one-time random jump  $ r_{rand}$, 
creating a two-number signature $ (r, s) $ that proves you signed a message, and then verifying that signature using only your public key $ Q = k \cdot G $ is the essence of ECDSA.

### Part A: How ECDSA Signing Works (using private key $ k $ and a one-time random jump $ R_{rand} $)
1. Hash the message to a fixed-size integer $ z $ (SHA-256 in our case).
2. Make a One-Time Random Jump ($ R_{rand} $):
   - Generate a fresh random integer $ u $ (used once and immediately thrown away).
   - Jump $ u $ times from the P-256 starting point $ G $ to land at a random point $ R_{rand} = u \cdot G = (x_{rand}, y_{rand}) $.
   - Keep the x-coordinate of that random landing spot as $ r $ (the first integer in the signature).
    $ r = x_{rand} $
3. Bind the message $ z $ and your private key $ k $ into $ s $:

   - Compute $ s = u^{-1}(z + r \cdot k) \mod n $,
    - where 
        - $ n $ is the order of the P-256 curve.
        - $ u $ is the one-time random integer generated in step 2.
        - $ z $ is the hash of the message.
        - $ k $ is your private key.
        - $ r $ is the x-coordinate of the random landing spot from step 2.
   - The signature is the pair $ (r, s) $.
4. Publish the signature $ (r, s) $ alongside the original message and your public key $ Q = k \cdot G $.

### Part B: How ECDSA Verification Works (using public key $ Q $ and signature $ (r, s) $)
1. what verifier has and doesn't have:
   - The verifier has the original message hash $ z $, the signature $ (r, s) $, your public key $ Q = k \cdot G $ , $ G $ (the standard starting point on the P-256 curve) and $ n $ (the order of the P-256 curve).
   - The verifier does not have your private key $ k $ or the one-time random integer $ u $.
2. Calculate two jump weights $ w_1 $ and $ w_2 $:
   - Compute the modular inverse of $ s $: $ s^{-1} \mod n $.
   - Compute the message weight: $ w_1 = z \cdot s^{-1} \mod n $.
   - Compute the signature weight: $ w_2 = r \cdot s^{-1} \mod n $.
3. Jump from $ G $ and from your public key $ Q $, then add them:
   - Start at the standard generator $ G $ and jump $ w_1 $ times to land at point $ P_1 $.
   - Start at your public key $ Q $ and jump $ w_2 $ times to land at point $ P_2 $.
   - Add the two points together using the elliptic curve's addition rules to get point $ P_{check} = P_1 + P_2 = (x_{check}, y_{check}) $.
4. Compare $ P_{check} $'s x-coordinate against $ r $:
   - If $ x_{check} \mod n = r $, then the signature is valid, and the verifier can be confident that the message was signed by the holder of the private key corresponding to public key $ Q $.
   - If they do not match, the signature is invalid, indicating that either the message or the signature has been tampered with. 

### Math:
#### From Part A (Signing): we have the following equations:
$$
R_{rand} = u \cdot G = (x_{rand}, y_{rand}) \\
r = x_{rand} \\
s = u^{-1}(z + r \cdot k) \mod n \\
u = s^{-1}(z + r \cdot k) \mod n
$$

#### From Part B (Verification): we have the following equations:
$$
Q = k \cdot G \\
w_1 = z \cdot s^{-1} \mod n \\
w_2 = r \cdot s^{-1} \mod n \\
P_1 = w_1 \cdot G \\
P_2 = w_2 \cdot Q \\
P_{check} = P_1 + P_2 = w_1 \cdot G + w_2 \cdot Q = (x_{check}, y_{check}) \\
P_{check} = z \cdot s^{-1} \mod n \cdot G + r \cdot s^{-1} \mod n \cdot Q \\
P_{check} = s^{-1} \mod n \quad (z \cdot G + r \cdot Q) \\
P_{check} = s^{-1} \mod n \quad (z \cdot G + r \cdot k \cdot G) \\
P_{check} = s^{-1} \mod n \quad (z + r \cdot k) \cdot G \\
P_{check} = u \cdot G \\
P_{check} = u \cdot G = R_{rand} \\
P_{check} = R_{rand} \\
(x_{check}, y_{check}) = (x_{rand}, y_{rand}) \\
x_{check} = x_{rand} \\
x_{check} = r
$$


## ECDSA signing and verification
How ECDSA signing and verification worked on your exact files (msg.txt, device.key, device.pub, and msg.sig) on the NIST P-256 (prime256v1) curve.

### Part 1: What Happened When You Ran ``` openssl dgst -sign ``` (Signing)

When you signed `msg.txt` (`"unlock door 42\n"`), OpenSSL performed four steps using your secret private key k:

#### Step 1: Hash `msg.txt` with SHA-256 to get z

Elliptic curves only accept fixed-size numbers, so OpenSSL hashed `"unlock door 42\n"` into a 256-bit integer z:
• Hex (z): `3041ff2ed53525fba2446e8ec470a23293f624179c11bb3a0e695a1b1af5dce0`
• Decimal (z): `21827622999136742003063843268030884775753614714577738857426496825928625544416`

#### Step 2: Generate a One-Time Secret Jump (u) and Land at $ R_{temp} $

OpenSSL generated a fresh, secret 256-bit random number u (used once and immediately thrown away) and jumped u times from the P-256 starting point G:
$$
R_{temp} = u \cdot G = (x_{temp},y_{temp})
$$

#### Step 3: Take $ x_{temp} $ as the First Half of Your Signature (r)

OpenSSL kept the x-coordinate of that random landing spot as `r` (the first integer in `msg.sig`):
• Hex (r): `88c3604aad59354113a5db268a6d2c923c76abbaff124980df5e33f327eca6f1`
• Decimal (r): `61859747165897083537582280498872378038847017426299238337745008370787363366641`

#### Step 4: Bind the Message (z) and Your Private Key (k) into s

OpenSSL locked your message hash z, your private key k, r, and the one-time random u together into `s` (the second integer in `msg.sig`) modulo the P-256 curve order n:
$$
s = u^{-1}(z + r \cdot k) \mod n
$$
• Hex (s): bd3f05dd1191914f6d99cc2817122800b04e4c6465cb87814883dd1aef387d79
• Decimal (s): 85598480216048525011595569451645202363144044401192441311642045851838616993145

### Part 2: How Someone Verifies `msg.sig` Using Only `device.pub`

Now suppose you send `msg.txt`, `msg.sig` (r, s), and `device.pub` $ Q = (Q_x, Q_y) $ to a door lock. 
The lock never sees your private key k or the random u, yet it can prove you signed `"unlock door 42\n"`:

#### Step 1: Re-hash `msg.txt` and Unpack the Public Inputs

• The lock hashes `msg.txt` itself to get the exact same z (`3041ff2e...dce0`).
• It reads `r` and `s` from `msg.sig`.
• It reads your public landing point $ Q = (Q_x, Q_y) $ from `device.pub` (01fc0670...9c8331, 74e66bd8...1ee19f) and confirms Q actually lies on the P-256 curve.

#### Step 2: Calculate Two Jump Weights (w₁ and w₂)

Using modular inverse math $ (s^{-1} \mod n )$, the lock splits the signature into two jump counts:
• Message weight $ (w_1 = z \cdot s^{-1} \mod n) $: b6789a5b1b379b6516ce9569e348ba08e78a09f334208a145387d59bd95e5cc2
• Signature weight $ (w_2 = r \cdot s^{-1} \bmod n) $: e2afcef71a26e9edcf9bff5cd5719013aea27b7b274c624f6c40830ae97a4e66

#### Step 3: Jump From G and From Your Public Key Q, Then Add Them

The lock performs two scalar multiplications on P-256 and adds the resulting points together using the curve's line-and-flip rule:
1. Start at standard generator G and jump w₁ times → lands at point P₁ (x = dbf439d6...5eb396).
2. Start at your public key Q and jump w₂ times → lands at point P₂ (x = a831712e...5be1e83).
3. Add P₁ + P₂ on the curve → lands at point $ P_{check} $.

#### Step 4: Compare $ P_{check} $ x-Coordinate Against r

Because Q = k ⋅ G, the math cancels out your unknown private key k and lands back on the exact random point $ R_{temp} $ from Step 2 of signing:
1. $P_{check}$ x-coordinate: 88c3604aad59354113a5db268a6d2c923c76abbaff124980df5e33f327eca6f1
2. Signature `r` from `msg.sig`: 88c3604aad59354113a5db268a6d2c923c76abbaff124980df5e33f327eca6f1

They match bit-for-bit. If someone changed "unlock door 42" to "unlock door 43", z and w₁ would change completely, $P_{check}$ would land somewhere else on P-256, and the door would stay locked.

``` python
import hashlib

msg = b"unlock door 42\n"
z_hex = hashlib.sha256(msg).hexdigest()
z_int = int(z_hex, 16)

p = 0xffffffff00000001000000000000000000000000ffffffffffffffffffffffff
a = p - 3
b = 0x5ac635d8aa3a93e7b3ebbd55769886bc651d06b0cc53b0f63bce3c3e27d2604b
n = 0xffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551
Gx = 0x6b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296
Gy = 0x4fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5

Qx = int("01fc0670ec79643d600f60613b083d1c36f211ea74b1bb3cae323a2b989c8331", 16)
Qy = int("74e66bd889074e044b5bc6dd91b92e8d11cb66378e08aab5e55da34fb81ee19f", 16)

r = int("88c3604aad59354113a5db268a6d2c923c76abbaff124980df5e33f327eca6f1", 16)
s = int("bd3f05dd1191914f6d99cc2817122800b04e4c6465cb87814883dd1aef387d79", 16)

def inv(x, m):
    return pow(x, -1, m)

def point_add(P, Q):
    if P is None: return Q
    if Q is None: return P
    x1, y1 = P
    x2, y2 = Q
    if x1 == x2 and (y1 + y2) % p == 0:
        return None
    if P == Q:
        lam = (3 * x1 * x1 + a) * inv(2 * y1, p) % p
    else:
        lam = (y2 - y1) * inv(x2 - x1, p) % p
    x3 = (lam * lam - x1 - x2) % p
    y3 = (lam * (x1 - x3) - y1) % p
    return (x3, y3)

def scalar_mult(k, P):
    res = None
    addend = P
    while k:
        if k & 1:
            res = point_add(res, addend)
        addend = point_add(addend, addend)
        k >>= 1
    return res

on_curve = (Qy * Qy - (Qx**3 + a*Qx + b)) % p == 0

s_inv = inv(s, n)
w1 = (z_int * s_inv) % n
w2 = (r * s_inv) % n

P1 = scalar_mult(w1, (Gx, Gy))
P2 = scalar_mult(w2, (Qx, Qy))
P_check = point_add(P1, P2)

print("z_hex:", z_hex)
print("z_int:", z_int)
print("on_curve:", on_curve)
print("w1_hex:", hex(w1)[2:].zfill(64))
print("w1_int:", w1)
print("w2_hex:", hex(w2)[2:].zfill(64))
print("w2_int:", w2)
print("P1_x_hex:", hex(P1[0])[2:].zfill(64))
print("P2_x_hex:", hex(P2[0])[2:].zfill(64))
print("P_check_x_hex:", hex(P_check[0])[2:].zfill(64))
print("P_check_x_int:", P_check[0])
print("r_hex:", hex(r)[2:].zfill(64))
print("match:", P_check[0] % n == r)
```


## Building a CSR (Certificate Signing Request)
### Need/Gap: 
`device.pub` is anonymous math. 
It carries zero information about which device or hardware generated it, so the broker has no way to distinguish your smart lock from a stranger's laptop.

### Create and Read a CSR:
Generate `device.csr` from your existing `device.key`
``` shell
openssl req -new -key device.key -out device.csr -subj "/O=AcmeIoT/CN=lock-42"
```
- req: Sub-command for "certificate request" (creating or reading CSRs).
- new: Build a brand-new CSR file.
- key device.key: Use the private key so OpenSSL can  pull out its matching public key and sign the application form with it.
- out device.csr: Save the resulting PEM-encoded CSR to device.csr.
- subj "/O=AcmeIoT/CN=lock-42": Fills in the Subject (identity) fields without prompting interactively: O = Organization (AcmeIoT), CN = Common Name (lock-42, the device's name)

### Open the raw file, then decode and verify what's inside
``` shell
openssl req -in device.csr -text -noout -verify
Certificate request self-signature verify OK
Certificate Request:
    Data:
        Version: 1 (0x0)
        Subject: O=AcmeIoT, CN=lock-42
        Subject Public Key Info:
            Public Key Algorithm: id-ecPublicKey
                Public-Key: (256 bit)
                pub:
                    04:01:fc:06:70:ec:79:64:3d:60:0f:60:61:3b:08:
                    3d:1c:36:f2:11:ea:74:b1:bb:3c:ae:32:3a:2b:98:
                    9c:83:31:74:e6:6b:d8:89:07:4e:04:4b:5b:c6:dd:
                    91:b9:2e:8d:11:cb:66:37:8e:08:aa:b5:e5:5d:a3:
                    4f:b8:1e:e1:9f
                ASN1 OID: prime256v1
                NIST CURVE: P-256
        Attributes:
            (none)
            Requested Extensions:
    Signature Algorithm: ecdsa-with-SHA256
    Signature Value:
        30:45:02:20:45:d9:bf:b0:90:08:b7:6d:37:bb:90:0d:a5:de:
        87:bd:82:ae:98:bf:c5:f6:9d:0d:a5:7f:7d:73:a0:9c:40:9d:
        02:21:00:da:5b:b1:08:fd:98:6a:c4:26:d5:82:6a:c3:47:17:
        7b:ab:5f:46:e4:59:1c:92:3b:45:63:f6:91:98:1b:37:46
```
- in device.csr: Read the CSR you just generated.
- text -noout: Decode the Base64 PEM wrapper into human-readable fields and hide the raw Base64 block.
- verify: Tells OpenSSL to check the signature at the bottom of the CSR using the public key stored inside the CSR itself.


CSR is just a proof of possesion of private key