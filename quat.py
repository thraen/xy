#!/usr/bin/python3
import numpy as np
# import quaternion
from quaternion import *
from math import pi

a = pi/8

q =from_euler_angles( a, 0, 0)
iq=from_euler_angles(-a, 0, 0)
p =from_euler_angles(0, a, 0)
ip=from_euler_angles(0,-a, 0)

# q =quaternion(cos( pi/4), 1, 0, 0)
# iq=quaternion(cos(-pi/4), 1, 0, 0)
# p =quaternion(cos( pi/4), 0, 1, 0)
# ip=quaternion(cos(-pi/4), 0, 1, 0)

# print(q * p)
# print(p * q)

# pqp⁻¹q⁻¹

ex = quaternion(0, 1, 0, 0)
ey = quaternion(0, 0, 1, 0)
ez = quaternion(0, 0, 0, 1)

z = (q * p * iq * ip)
# z = (q * iq * p  * ip)

print(z * ex * z.conjugate())
print(z * ey * z.conjugate())
print(z * ez * z.conjugate())

# print(q * p * iq * ip)

# print(q * p * ip * iq)

# q=from_euler_angles(0, 0, 0)

# a = np.array([q, p])
# np.exp(a)
