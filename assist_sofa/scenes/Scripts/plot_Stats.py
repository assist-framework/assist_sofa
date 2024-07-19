import numpy as np
import matplotlib.pyplot as plt
import os

#exec(open('../../../../../../../gitlab.inria.fr/specular/sofa-scene/colliding-organs/xml/Exported_Stats.py').read())

path = '../Data/Exported_Stats_'
options=['MOR','asyncPrecond','asyncPrecond_IsoDOFs','asyncPrecond_IsoDOFs_MOR','asyncPrecond_MOR']
#labels_list=[labels_MOR, labels_asyncPrecond, labels_asyncPrecond_IsoDOFs, labels_asyncPrecond_IsoDOFs_MOR]
#data_list=[data_MOR, data_asyncPrecond, data_asyncPrecond_IsoDOFs, data_asyncPrecond_IsoDOFs_MOR]

for i in range(len(options)):
    path_file = path + options[i] + '_Sofa.py'
    check_file = os.path.isfile(path_file)

    print('checking file ', path_file)

    if (check_file):
        exec(open(path_file).read())
        print('The file with option ', options[i], ' has been found !','\n')
    else:
        print('/!\ WARNING !!! The file with option ', options[i], ' has NOT been found !!!','\n')
    print('\n')

labels_list = []
data_list = []
steps_list = []
activeOptions = []

try: labels_MOR
except NameError:
    labels_MOR = None
    data_MOR = None
    steps_MOR = None
else:
    labels_list.append(labels_MOR)
    data_list.append(data_MOR)
    steps_list.append(steps_MOR)
    activeOptions.append(0)

try: labels_asyncPrecond
except NameError:
    labels_asyncPrecond = None
    data_asyncPrecond = None
    steps_asyncPrecond = None
else:
    labels_list.append(labels_asyncPrecond)
    data_list.append(data_asyncPrecond)
    steps_list.append(steps_asyncPrecond)
    activeOptions.append(1)

try: labels_asyncPrecond_IsoDOFs
except NameError:
    labels_asyncPrecond_IsoDOFs = None
    data_asyncPrecond_IsoDOFs = None
    steps_asyncPrecond_IsoDOFs = None
else:
    labels_list.append(labels_asyncPrecond_IsoDOFs)
    data_list.append(data_asyncPrecond_IsoDOFs)
    steps_list.append(steps_asyncPrecond_IsoDOFs)
    activeOptions.append(2)

try: labels_asyncPrecond_IsoDOFs_MOR
except NameError:
    labels_asyncPrecond_IsoDOFs_MOR = None
    data_asyncPrecond_IsoDOFs_MOR = None
    steps_asyncPrecond_IsoDOFs_MOR = None
else:
    labels_list.append(labels_asyncPrecond_IsoDOFs_MOR)
    data_list.append(data_asyncPrecond_IsoDOFs_MOR)
    steps_list.append(steps_asyncPrecond_IsoDOFs_MOR)
    activeOptions.append(3)

try: labels_asyncPrecond_MOR
except NameError:
    labels_asyncPrecond_MOR = None
    data_asyncPrecond_MOR = None
    steps_asyncPrecond_MOR = None
else:
    labels_list.append(labels_asyncPrecond_MOR)
    data_list.append(data_asyncPrecond_MOR)
    steps_list.append(steps_asyncPrecond_MOR)
    activeOptions.append(4)



def plotData(labels,data,steps):
    for i in range(len(labels)):
        x = steps[i]
        plt.plot(x, data[i], c=np.random.rand(3,), label=labels[i])

    plt.legend()
    plt.show()


def dataPerLabel(label0):
    for i in range(len(labels_list)):
        for j in range(len(labels_list[i])):
            if (label0 == labels_list[i][j]):
                x = steps_list[i][j]
                plt.plot(x, data_list[i][j], c=np.random.rand(3,), label=options[activeOptions[i]])


                f = open('Stats.txt','a')
                simuData=[label0,' for ', options[activeOptions[i]], ' : ']
                f.writelines(simuData)
                f.write('\n')

                for idx in range(len(x)):
                    f.write('(')
                    f.write(str(x[idx]))
                    f.write(',')
                    f.write(str(data_list[i][j][idx]))
                    f.write(')')
                    f.write('\n')

                f.write('\n')
                f.close()

    f = open('Stats.txt','a')
    f.write('\n')
    f.write('----------------------------------------------------------------------------------------------------------')
    f.write('\n')

    f.close()


    plt.title(label0)
    plt.legend()
    plt.show()









