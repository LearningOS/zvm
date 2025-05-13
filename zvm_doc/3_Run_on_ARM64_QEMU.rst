在ARM QEMU上运行ZVM
======================


1. QEMU 平台构建ZVM镜像
-----------------------

拉取镜像并进入工作区：

.. code:: shell

   cd ~/zvm_workspace/zvm

1） 使用脚本文件构建ZVM镜像：

.. code:: shell

   ./auto_zvm.sh build qemu_max_smp

或者使用命令行构建镜像:

.. code:: shell

   west build -b qemu_max_smp samples/subsys/zvm


2） 生成ZVM镜像文件如下:

.. code:: shell

    build/zephyr/zvm_host.elf


2. QEMU 平台运行ZVM(非定制镜像)
-------------------------------

如果不想自己去定制Linux和Zephyr的镜像文件，本项目提供了直接可以在平台上执行的镜像文件，
可以在使用如下方法拉取已经定制好的镜像,首先进入zvm_workspace目录：

.. code:: shell

    cd  ~/zvm_workspace
    git clone https://gitee.com/hnu-esnl/zvm_vm_image.git

切换到zvm_vm_image/qemu_max/linux/debian/目录下，生成debian.cpio.gz:

.. code:: shell

    cd zvm_vm_image/qemu_max/linux/debian/
    ./merge.sh


随后返回zvm工作区，将镜像放置代码仓指定位置：

.. code:: shell

    cd ~/zvm_workspace/zvm
    cp ../zvm_vm_image/qemu_max/zephyr/zephyr.bin zvm_config/qemu_platform/hub/
    cp ../zvm_vm_image/qemu_max/linux/Image_withoutFS zvm_config/qemu_platform/hub/
    cp ../zvm_vm_image/qemu_max/linux/Image_withoutFS zvm_config/qemu_platform/hub/
    cp ../zvm_vm_image/qemu_max/linux/debian/debian.cpio.gz zvm_config/qemu_platform/hub/

此时，在zvm_config/qemu_platform/hub目录下有Linux和zephyr虚拟机的镜像，直接执行如下命令即可运行：
（注1：上述仓库中镜像可以选择下单个或者多个）

（注2：上述仓库中zephyr镜像提供bin，elf二种格式，ZVM的默认配置下是支持BIN镜像运行）

（注3：如若想要运行ELF格式的镜像，请修改auto_zvm.sh:46处文件名为对应ELF文件名,并在ZVM项目中修改samples/_zvm/prj.conf文件，
在该文件中启动CONFIG_ZVM_ELF_LOADER宏）

（注4：如果要运行linux guest os，请修改auto_zvm.sh:47行处linux镜像名为自己想运行的linux镜像）

.. code:: shell

   ./auto_zvm.sh debugserver qemu_max_smp


3. QEMU 平台使用zvm启动虚拟机
-------------------------------

运行zvm平台后可见以下内容：

.. figure:: https://gitee.com/openeuler/zvm/raw/master/zvm_doc/figure/zvm_platform.png
   :align: center

其中前两行表明平台的输出端口被重定向到/dev/pts/1和/dev/pts/2，标签分别为serial1和serial2


连接对应的虚拟机窗口
~~~~~~~~~~~~~~~~~~~~~~~~~~

新建两个终端窗口：

窗口1：

.. code:: shell

   screen /dev/pts/1

窗口2：

.. code:: shell

   screen /dev/pts/2

(screen后接对应虚拟机的输出端口重定向去向)

在完成对应虚拟机的创建和运行之后，新窗口上会出现相应的虚拟机终端界面。


在zvm窗口上输入如下命令查看平台支持的指令：

.. code:: shell

   zvm help

启动Zephyr虚拟机
~~~~~~~~~~~~~~~~~~~~~~~~~~

（1）创建Zephyr虚拟机:
+++++++++++++++++++++++++++++

   .. code:: shell

      zvm new -t zephyr


（2）运行Zephyr虚拟机:
+++++++++++++++++++++++++++++

   .. code:: shell

      zvm run -n 0

(-n后面的数是虚拟机的对应ID，假设创建所得虚拟机的VM-ID：0)


启动Linux虚拟机
~~~~~~~~~~~~~~~~~~~~~~~~~~

（1）创建Linux虚拟机:
+++++++++++++++++++++++++++++

   .. code:: shell

      zvm new -t linux


（2）运行Linux虚拟机:
+++++++++++++++++++++++++++++

   .. code:: shell

      zvm run -n 2

(-n后面的数是虚拟机的对应ID，假设创建所得虚拟机的VM-ID：2)


成功运行
~~~~~~~~~~~~~~~~~~~~~~~~~~

.. figure:: https://gitee.com/openeuler/zvm/raw/master/zvm_doc/figure/Run%20successfully.png
   :align: center


`Prev>> 主机开发环境搭建 <https://gitee.com/openeuler/zvm/blob/master/zvm_doc/2_Environment_Configuration.rst>`__
`Next>> 在RK3568上运行ZVM <https://gitee.com/openeuler/zvm/blob/master/zvm_doc/4_Run_on_ROC_RK3568_PC.rst>`__



参考资料：
-----------
[1] https://docs.zephyrproject.org/latest/index.html

[2] https://gitee.com/cocoeoli/arm-trusted-firmware-a
