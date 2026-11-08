"""Reproduce original halfband allpass coefficients; offline engineering only.

Requires NumPy and SciPy (BSD-3-Clause), never linked or shipped in the app.
"""
import numpy as np
import sys
from scipy.optimize import least_squares

w = np.linspace(0.55*np.pi, np.pi-1e-6, 700)
z = np.exp(-2j*w)

def response(coefficients):
    even = np.ones_like(z)
    odd = np.ones_like(z)
    for a in coefficients[0::2]:
        even *= (a+z)/(1+a*z)
    for a in coefficients[1::2]:
        odd *= (a+z)/(1+a*z)
    return 0.5*(even+np.exp(-1j*w)*odd)

count = int(sys.argv[1]) if len(sys.argv)>1 else 12
initial = np.sin(np.linspace(0.05, 1.47, count))**2
result = least_squares(lambda a: np.abs(response(a)), initial, bounds=(0.00001,0.99999),
                       max_nfev=4000, ftol=1e-14, xtol=1e-14, gtol=1e-14)
print("even", [float(a) for a in result.x[0::2]])
print("odd", [float(a) for a in result.x[1::2]])
print("stopband dB", 20*np.log10(np.max(np.abs(response(result.x)))))
