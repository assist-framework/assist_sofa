import sys
import numpy
import libros2_pylib as pylib
import libros2_pybinding_general as pybinding_general

incr = 0
CTX=pylib.root()

def method():
    global incr, CTX

    intVal = CTX.get_data("SofaOutputPoints").get_value()
    CTX.get_data("SofaInputPoints").set_value(intVal)
    print("Updated vector !")
    print(" ")

    return

