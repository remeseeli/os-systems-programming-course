def bitsum(a, b):
    while b != 0:
        mbit = a & b
        a = a ^ b
        b = mbit << 1
    return a