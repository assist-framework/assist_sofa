import numpy as np
import matplotlib.pyplot as plt
import libassist_pylib as pylib


vec_cst = []
vec_it = []

def extractSolverData(cst,it):
    global vec_cst, vec_it

    vec_cst.append(cst)
    vec_it.append(it)




def exportSolverData(filename):
    global vec_cst, vec_it

    print("vec_cst : ", len(vec_cst), "    vec_it : ", len(vec_it),"\n")

    x = [i for i in range(len(vec_cst))]

    plt.plot(x, vec_cst, c=np.random.rand(3,), label="# constraints")
    plt.plot(x, vec_it, c=np.random.rand(3,), label="# iterations")

    plt.legend()
    plt.show()


    f = open('SolverData.txt','a')
    simuData=['Launched scene : ', str(filename), '\n', 'Number of Constraints : ']
    f.writelines(simuData)
    f.write('\n')

    for i in range(len(vec_cst)):
        f.write('(')
        f.write(str(i))
        f.write(',')
        f.write(str(vec_cst[i]))
        f.write(')')
        f.write('\n')

    f.write('\n')
    simuData_it=['Number of Iterations : ']
    f.writelines(simuData_it)
    f.write('\n')

    for i in range(len(vec_it)):
        f.write('(')
        f.write(str(i))
        f.write(',')
        f.write(str(vec_it[i]))
        f.write(')')
        f.write('\n')

    f.write('\n')
    f.write('----------------------------------------------------------------------------------------------------------')
    f.write('\n')

    f.close()

