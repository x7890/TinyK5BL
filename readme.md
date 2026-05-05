# Tiny K5/K6 BootLoader

用于旧版芯片UV-K5/K6的精简的引导程序（BootLoader），免拆机实现刷机和多固件切换（EEPROM需扩容4Mbit容量以保存固件）。

* 无需拆机即可刷入（或切换回官方、LOSEHU版本BootLoader），避免拆机导致的侧键接触不良、屏幕进灰等问题。
* BootLoader体积精简到4KB（包括英文字库），启动速度快。刷机过程显示进度，FLASH LED亮表示正在擦写一个扇区。BootLoader模式下也可以读写EEPROM。
* 支持的固件位置：
    * #1-#4，4个传统60KB大固件：0x44000+1024×60×(0-3)，与LOSEHU多固件系统槽位相同
    * #5，新增60KB大固件：0x20000+1024×60×0，不兼容LOSEHU中文输入法
    * #6，新增60KB大固件：0x20000+1024×60×1，不兼容LOSEHU中文输入法、LOSEHU-SI4732
    * #7，新增8KB小固件：0x20000+1024×60×2，不兼容LOSEHU-SI4732
    * #8-#9，新增8KB小固件：0x40000+1024×8×(0-1)，会导致LOSEHU BootLoader无法使用
    * 可直接在机器上加载（LOAD）和保存（SAVE）
    * 如未扩容，则只能用于刷机，无法实现多固件
* 小固件（APP）说明：
    * APP为RAM中运行，目前未完善，尤其是这种结构不能及时响应按键操作
    * 提供闪灯、简易FM收音机、简易频谱仪三个示例
    * BootLoader占用的RAM（小于1KB）位于16K RAM的最高地址，栈从BootLoader未占用的最高地址向低地址分配；APP从最低地址开始使用剩余所有可用RAM
    * APP的全局变量仅在LOAD时加载，因此可通过SAVE保存和恢复
    * APP用到的某些系统函数位于BootLoader中，以减小体积

### 注意事项

* **硬件能力不代表法律允许**。不论你是否使用本固件，都应自行遵守相关法律规定和道德准则，并对自己的行为负责。作者不承担本固件造成的法律、道德或其他问题。
* 修改BootLoader风险远高于烧写普通固件，可能导致机器变砖、需要拆机救砖，应**仅可能避免修改BootLoader区域**。使用前请确保自己会使用ST-Link等工具救砖，或认识具备救砖能力的朋友，他们测试之后，自己再使用。只要BootLoader区域未被破坏，通常不需要拆机救砖。
* 仅适用于旧版（DP32G030）芯片的UV-K5/K6，**不要用在错误的机型上**。如果发现不兼容，请不要再使用。

### 操作步骤

* 刷机之前请先备份EEPROM！
* 刷机：关闭电源，按住PTT并重新开机，进入BootLoader。使用泉盛官方升级工具（或其他工具）烧写`boot.packed.bin`后，按M键，则会替代原有BootLoader，刷机完成（只需操作一次）。
* 使用：关闭电源，按住PTT并重新开机，进入新的BootLoader。选中大固件槽位后支持LOAD和SAVE，选择小固件槽位后直接启动。
* 可使用`k5flash.bat`烧录固件和操作槽位（每次只能操作一个固件）。原有LOSEHU的多固件写入工具同样可使用，但需运行他的固件进行操作。
* 后悔药：只要仍有可正常使用的BootLoader，烧录`boot_switch`文件夹下的`boot_switch.packed.bin`后，按侧键1烧录回泉盛官方BootLoader，按侧键2烧录LOSEHU多系统BootLoader（还需要使用他的固件写入字库、EEPROM固件等[额外内容](https://github.com/losehu/uv-k5-bootloader-custom/blob/main/Losehu%20Bootloader说明书.pdf)）。如果无法进入BootLoader，则只能拆机救砖。
* 可自制蓝牙写频线方便刷机。制作方法：购买SPP蓝牙串口模块，给电源并联大电容（可选择1000μF大电容抑制蓝牙噪声串扰，但会导致上电时拉低PTT并进入BootLoader），并焊接引出线；引出线先连接到USB转TTL串口模块上，修改波特率为38400；然后移除串口模块，引出线套上热缩管，重新焊接到音频头或K头上，见`img_spp.jpg`。配对后，在系统设置“蓝牙和其他设备”-“更多蓝牙选项”-“COM端口”中删除“传入”方向的端口（写频时选“传出”方向的端口），可更改端口号（如改为COM100）以便于识别。

### 代码说明
* 代码追求极度简洁，尽可能使用减小FLASH体积的写法，避免多余的内容，尽量使用芯片上电后的默认值，尽可能不使用芯片文档未提到的内容。有一些功能实现来源于实际测试，很可能与其他代码不兼容，并且可能只适合某些机器。
* 使用PowerShell作为编译和通信工具，无需Python环境，只支持Windows。需要安装arm-none-eabi-gcc工具链和make，并添加到PATH环境变量。
* 硬件连线上要感谢[mentalDetector的PCB原理图](https://github.com/mentalDetector/Quansheng_UV-K5_PCB_R51-V1.4_PCB_Reversing_Rev._0.9)。没有原理图，我就无法通过引脚驱动外设。
* NVR区数据、BK1080和BK4819的驱动参考了[DualTachyon逆向工程](https://github.com/DualTachyon/uv-k5-firmware)，基于[Apache协议](http://www.apache.org/licenses/LICENSE-2.0)的数据定义和逻辑，代码为全部重写。感谢他的原始代码还有他的衍生代码，因为实测中发现，如果只参照文档，不向某些寄存器写入特殊的值，则很多功能无法生效。为保持协议兼容性，本套代码也使用Apache协议。

```
http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
```
