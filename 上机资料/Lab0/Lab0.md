# 课下
> 在 hello_os.sh 所处的目录新建一个名为 BBB 的文件

注意如果直接输出到 BBB 中（用相对路径），该文件会存储在运行命令的地方，而不一定是hello_os.sh 所处的目录，因此应该通过 `SCRIPT_DIR=$(cd "$(dirname "$0")"; pwd)` 先获取脚本所在位置的绝对位置，再拼接出完整的路径 `TARGET_PATH="$SCRIPT_DIR/$TARGET_NAME"`

> 输出特定字符串所在的行数

`grep -n 字符串 文件` 输出的是 `行号：该行的具体内容`
剪切内容 `cut -d: -f1` `-d:` 定义分隔符为冒号，`-f1` 取第一个字段
用 `|` 管道连接

`awk `
`-v search="字符串"` 将字符串值赋给 awk 内部变量 search，`-v` 传递变量
`'$0 ~ search {}'` $0 代表当前整行的内容，`~` 是 awk 的匹配运算符（左边的字符串是否包含右边的模式）如果满足执行大括号中的内容
`print NR` NR 是 awk 的内置变量，记录当前正在处理的是第几行

> 子目录的 Makefile 只编译，父目录的 Makefile 进行链接

外层的先调用内层的 Makefile 再链接，`$(MAKE) -C 子文件夹名` 调用内部的 make 命令，`$(MAKE) -C 子文件夹名 clean` 调用内部的 make clean 命令
如果想要进入子目录中使用 make 命令，需要 `cd 子文件夹 && make` 注意要写到同一行或者使用 `\` 续行，因为 Makefile 中每一行都是一个独立的子 Shell，下一行又会回到当前所在目录

> .h 头文件应该如何编译

.h 头文件只参与到编译阶段，在链接阶段没有作用，目的是告诉编译器外部定义的函数/变量，通过 `gcc -I头文件所在文件夹 -c xxx.c -o xxx` ，如在上一文件夹中的 include 中，则要写 `-I../include`

# 指导书

Makefile 中可以使用变量，变量赋值的基本语法是 `变量名 :=变量值`，通过 `$(变量名)` 来访问变量的值（简单展开变量式，直接替换）

`chmod` 权限设定 `chmod [ugoa...][+-=][rwxX]`
u 表示该文件的拥有者，g 表示与该文件的拥有者属于同一个群组，o 表示其他以外的人，a 表示这三者皆是。+ 表示增加权限、- 表示取消权限、= 表示唯一设定权限。r 表示可读取，w 表示可写入，x 表示可执行，X 表示只有当该文件是个子目录或者该文件已经被设定过为可执行

`awk` 处理文本文件的语言 `awk 'pattern action'file,pattern`
命令中出现的 `$n` 代表每一行中用空格分割后的第 n 项，`-F字符` 用来指定用于分割的字符

## Linux 基础操作
- `cd` 切换目录
	-  `cd ~` 回到当前用户主目录
	- `cd ..` 返回上一级目录
- `ls` 查看目录文件，`-a` 显示隐藏文件，`-l` 每行只列一个文件
- `mkdir` 创建目录，`-p` 递归建立
- `pwd` 查看当前目录的绝对路径
- `rmdir` 删除一个**空的**目录
- `touch 文件名` 创建一个文件
- `rm` 删除文件，`-r` 递归删除目录，`-f` 强制删除，`-i` 逐一确认，`rm -rf /` 删所有
- `cp 源文件 目标路径` 复制
- `mv 源文件 目标路径` 移动，`mv 旧名 新名` 重命名，`-v` 输出日志，`-u` 更新模式，只有目标文件不存在或源文件比目标文件更新时才会更新
- `diff 文件1 文件2` 比较纯文本文件
- `vim 文件名` 编辑器
- `find [路径]` 递归显示目录下文件，`find [路径] -name 文件名` 递归查找符合文件名的文件
- `head 文件名` 默认显示前十行内容，`-n` 指定行数，`-c` 指定字节，`-n -行数` 显示除了最后几行以外的全部
- `tail 文件名` 默认显示末尾十行内容，`-n` 指定行数，`+` 从特定行开始显示，`-f` 实时追踪文件，会在新内容写入时自动刷出新行
- `grep PATTERN FILE` 匹配文件内的内容查找文件和位置，`-a` 不忽略二进制数据，`-i` 忽略大小写，`-r` 从目录中递归查找，`-n` 显示行号
- `tree` 输出目录的文件树
- `man 命令` 帮助
- `cat` 将文件内容输出到标准输出

# 补充知识
## 常用命令
-  `echo` 输出，`-n` 不换行，`-e` 转义符号生效，如 `\n`
- `sed` 一定要用 `-i` 才能改文件内容，`-n` 是静默模式，用 p 一定要搭配-n
```bash
sed "s/$old/$new" file.txt  #只替换每行出现的第一个匹配项 
sed "s/$old/$new/g" file.txt # 替换所有
sed "2s/$old/$new/g" file.txt # 只在第二行全局替换
sed 's/[0-9]/#/g' file.txt # 正则匹配，把0-9都换成#
sed '1,5s/old/new/g' file.txt    # 第1-5行全部替换
sed '/error/s/old/new/g' file.txt # 只在包含 error 的行替换
sed 's/[0-9]/#/g' file.txt       # 所有数字替换为 #
sed 's/^/>>> /' file.txt         # 每行开头添加 >>>
sed 's/$/ END/' file.txt         # 每行结尾添加 END

sed '/line 1/d' file.txt # 删除包含“line 1”的所有行
sed '/line 1$/d' file.txt # 删除以“line 1”结尾的行
sed '/^line 1$/d' file.txt # 删除内容正好是“line 1”的行（^代表行首，$代表行尾）
sed '/^$/d' file.txt # 删除所有空行
sed '2,/line 1/d' file.txt # 从第二行开始删直到遇到第一个包含“line 1”的行
sed '/line 1/,/line 3/d' file.txt # 删除从匹配“line 1”到匹配“line 3”之间的所有行
sed '1,5d' file.txt # 删除第1-5行
sed '2,4!d' file.txt # 取反：只保留2-4行
sed '$d' file.txt  # 删除最后一行

sed -n '1,5p' file.txt # 只打印第1-5的内容
sed -n '2,\$p' file.txt #打印第二行到结尾的内容，\$代表到结尾
sed -n '/pattern/p' file.txt # 打印包含指定字符串的行,字符串左右要加/
sed -n '$1,$(($2-1))' file.txt #打印参数1到参数2(不含)的行
sed -n '/start/,/end/p' file.txt # 打印 start 到 end 之间的内容

sed '3a新内容' file.txt     # 在第3行后添加
sed '1,3a新内容' file.txt   # 在第1-3行每一行后都添加
sed 'a新内容' file.txt      # 每一行后都添加
sed '$a新内容' file.txt     # 最后一行后添加（文件末尾）注意不能是空文件

sed '3i新内容' file.txt     # 在第3行前插入
sed '1,3i新内容' file.txt   # 在第1-3行每一行前都插入
sed 'i新内容' file.txt      # 每一行前都插入

sed '3c新内容' file.txt     # 用新内容替换第3行
sed '1,3c新内容' file.txt   # 用新内容替换第1-3行（合并为一行）

sed -i.bak 's/old/new/g' file.txt    # 修改并生成备份

# 执行多个命令
sed -e 's/old/new/' -e '2d' file.txt # -e用来连接多个命令
sed -n '/pattern/ s/old/new/p' file.txt # 查找含有pattern的行并进行替换，只打印替换后内容

# 执行多个命令也可以用分号分隔
sed 's/old/new/; 2d' file.txt

sed '=' file.txt                     # 显示行号
sed 'N' file.txt                     # 合并当前行和下一行
sed 's/\t/ /g' file.txt              # tab 替换为空格
sed '/^#/d' file.txt                 # 删除注释行
sed '/^$/d' file.txt                 # 删除空行
```
- `grep` 查找
```bash
grep "pattern" file.txt      # 在文件中搜索pattern
grep -n "pattern" file.txt   # 显示行号
grep -v "pattern" file.txt   # 显示不包含关键词的行
grep -i "pattern" file.txt   # 忽略大小写
grep -r "pattern" ./         # 递归搜索目录
grep -w "word" file.txt      # 精确匹配单词，自动分辨单词边界
grep -c "pattern" file.txt   # 统计匹配总行数
grep -l "pattern" *.txt      # 只显示包含匹配的文件名
grep -L "pattern" *.txt      # 只显示不匹配的文件名
grep -A2 "pattern" file.txt  # 显示匹配行及后2行
grep -B2 "pattern" file.txt  # 显示匹配行及前2行
grep -C2 "pattern" file.txt  # 显示匹配行及前后各2行
grep -a "Hello" file.txt     # 不管是不是二进制文本，把所有内容都当成文本一样读取和显示
grep -x "Hello World" file.txt #精确匹配整行
grep -E "WARN|ERROR|FATAL" log.txt # 查找包含 WARN 或 ERROR 或 FATAL 的行，-E表示解析|成或
```
- `awk`
`print` 里的内容需要用单引号保护起来
常用变量

| 变量             | 含义                           | 示例                               |
| -------------- | ---------------------------- | -------------------------------- |
| `$0`           | 整行内容                         | `awk '{print $0}'`               |
| `$1`, `$2`...  | 第1、2...个字段                   | `awk '{print $1, $2}'`           |
| `NF`           | 当前行的字段数                      | `awk '{print NF}'`               |
| `NR`           | 当前行号                         | `awk '{print NR, $0}'`           |
| `FS`           | 字段分隔符（默认空格/制表符）              | `awk -F: '{print $1}'`           |
| `OFS`          | 输出字段分隔符（默认空格）                | `awk -v OFS=',' '{print $1,$2}'` |
| `RS`           | 记录分隔符（默认换行符）                 | `awk -v RS='' '{print}'`         |
| `ORS`          | 输出记录分隔符（默认换行符）               | `awk -v ORS='---' '{print}'`     |
```bash
awk '/Alice/ {print}' students.txt # 匹配包含Alice的行，并输出该行
awk '$2 > 18 {print $1, "年龄:", $2}' students.txt # 条件匹配
awk '{sum=0; for(i=2;i<=3;i++) sum+=$i; print $1, "总分:", sum}' students.txt # 循环匹配
awk '{printf "姓名:%-10s 年龄:%3d 分数:%3d 等级:%s\n", $1, $2, $3, $4}' students.txt # 格式化
echo "Alice,18;85" | awk -F '[,;]' '{print $1, $2, $3}' # 多个分隔符
```
- `cut` 分割
```bash
cut -c 1-5 file.txt          # 截取每行第1-5个字符，-c基于字符截取
cut -c 1,3,5 file.txt        # 截取第1、3、5个字符
cut -c 3- file.txt           # 截取第3个字符到行末
cut -c -5 file.txt           # 截取前5个字符
cut -d ',' -f 2 data.csv     # 截取CSV文件的第2列，-d基于字段截取，-f指定列
cut -d ':' -f 1 /etc/passwd  # 截取用户名
cut -d ' ' -f 1-3 file.txt   # 截取第1-3个字段
cut -d ',' -f 2,4 file.csv   # 截取第2和第4列
cut -d ',' -f 2-5 file.csv   # 截取第2-5列
cut --complement -f 2 file   # 除了第2列的其他列
# ❌ 错误做法：会清空原文件
cut -c 1-5 file.txt > file.txt# file.txt 变成空文件！
# ✅ 正确做法：使用临时文件
cut -c 1-5 file.txt > tmp.txt && mv tmp.txt file.txt
```
- `cat` 查看/拼接
```bash
cat file.txt
cat a.txt b.txt > merged.txt
cat *.txt > all.txt  
cat file*.txt | grep "error" > errors.txt
cat > test.txt #可以直接交互，按ctrl+D结束

-n  显示行号    cat -n file.txt
-b  显示行号（空行不编号）  cat -b file.txt
-s  压缩连续空行    cat -s file.txt
-E  在每行末尾显示$ cat -E file.txt
-T  将制表符显示为^I    cat -T file.txt
-A  显示所有特殊字符（-vET）    cat -A file.txt
```
- `find` 查找文件/文件名
```bash
find /home -name "file.txt"      # 精确查找文件
find . -name "*.log"             # 查找所有.log文件
find /etc -iname "*.conf"        # 忽略大小写查找
# find . 从当前目录开始输出./test，find .. 从上一目录开始输出../test
find . -maxdepth 1 -name "*.txt"     # 只在当前目录查找
find / -maxdepth 2 -name "config"    # 最多递归2层
# find / 从绝对路径开始找输出/home/，find code 从当前下的子目录找输出/code/test
find . -type f -name "*.sh"          # 只查找普通文件
find . -type d -name "test"           # 只查找目录
```
- `chmod` 设置权限
`chmod 数字/符号 文件名`
分为所有者 u，用户组 g，其他人 o
数字法：读取(r)=4，写入(w)=2，执行(x)=1，无权限(-)=0，字符每三个一断，分别加和给出三个数字的模式
符号法：`u=[rwx], g=[rwx], o=[rwx]` 无权限直接空着即可
- `wc` 统计
```bash
wc file.txt                    # 显示：行数 单词数 字节数 文件名
wc -l file.txt                 # 只显示行数
wc -w file.txt                 # 只显示单词数
wc -c file.txt                 # 只显示字节数
wc *.txt                       # 统计所有txt文件
wc -l file1.txt file2.txt      # 显示每个文件的行数和总行数
```
- `sort` 排序
```bash
sort file.txt                       # 按字母顺序排序
sort -r file.txt                    # 逆序排序
sort -n numbers.txt                 # 按数字大小排序

sort -k 2 data.txt                  # 按第2列排序（默认空格/TAB分隔）
sort -k 3 -n scores.txt             # 按第3列数字排序

sort -t ',' -k 2 data.csv           # -t ','：指定逗号作为字段分隔符 -k 2：按第2个字段排序
sort -u file.txt                    # 排序并去重（相当于 sort | uniq）
```
- `diff`
```bash
diff -b file1.txt file2.txt  # 忽略空白差异
diff -B file1.txt file2.txt  # 忽略空行差异
diff -q file1.txt file2.txt  # 仅报告是否有差异
diff -i file1.txt file2.txt  # Hello 和 hello 视为相同
diff -w file1.txt file2.txt  # 比 -b 更彻底，忽略所有空格和制表符
diff -y file1.txt file2.txt  # 并排显示
diff -u file1.txt file2.txt  # 统一格式

diff dir1/ dir2/             # 比较两个目录
diff -r dir1/ dir2/          # 递归比较子目录
diff -rq dir1/ dir2/         # 只显示哪些文件不同
```
- `xargs` 转换接头
因为 `rm`、`cp`、`mkdir` 不支持从管道读取数据，需要在 `|` 后面跟着 `xargs`
```bash
find . -name "*.c" | xargs -I {} cp {} backup/ # `xargs` 默认只能把参数放在命令最后。使用 `-I {}` 可以自定义位置
echo "a b c d e" | xargs -n 2 # -n限制参数个数
find . -name "*.txt" -print0 | xargs -0 rm # `-print0` 用 `\0`（空字符）作为分隔符，而 `xargs -0` 也能识别这个符号，防止带空格的文件名
```
## 命令中括号的用法
- `$(命令)` 或反引号框起来执行命令并替换输出到这个位置
- `${}` 取变量的值，适合用于变量前后还有内容的时候，如 `exam_${1}.sh`，`${#VAR}` 返回字符串的长度，`${VAR:-default}` 如果变量为空会返回自定义的default，`${VAR:0:5}` 字符串截取，`${VAR/old/new}` 字符串替换
- `$[]` 和 `$(())` 数值计算并将其返回
- `(())` 双小括号用于算术表达式
- `[[]]` 双中括号用于逻辑判断，且可以直接使用逻辑运算，前后需要空格
- `''` 单引号只会原封不动保留引号内所有字符，`""` 双引号允许对特定字符进行特殊处理
- `$#` 传递的参数个数
- `$*` 一个字符串，内容是传递的全部参数
- `$?` 上一个命令的退出状态，0 代表成功，不同数字代表不同退出状态
- Shell里的变量赋值等号前后**不能有空格**
## 语句
如果 `then/do` 要与条件写在同一行，需要用分号; 隔开
### 条件语句
```bash
if [ condition ] #注意[]要和语句之间有空格,if和[之间也要有空格
then
	commands
elif [ condition2 ]
then
	commands
fi
```
### 循环语句
```bash
count=1 #注意一定不要有空格
while[ $count -le 5 ]
do
	commands
	((count++)) # 一定别忘了这个
done
```
```bash
#按行读文件
while read line
do
	echo "行：$line"
done < input.txt # 从input.txt中读取
```
### 选择语句
```bash
case $choice in
	"模式1")
		commands
		;; #相当于break
	"模式2" | "模式3") # | 表示或
		commands
		;;
	*) #相当于default
		commands
		;;
esac
```
### For 循环
```bash
for 变量 in 值1 值2 值3(或*.后缀) # for i in {1..20}中间是两个.
do
	commands
done
```
```bash
for ((i=0; i<5; i++))
do
	commands
done
```
## 重定向
```bash
> file     # 将 stdout 输出到文件（等价于 1>file）
2> file    # 将 stderr 输出到文件
&> file    # 将 stdout 和 stderr 都输出到文件
2>&1       # 将 stderr 合并到 stdout
>&2        # 将 stdout 输出到 stderr
```
## 字符串比较
| 符号           | 含义                   | 示例                  |
| :----------- | :------------------- | :------------------ |
| `=` 或 `==`   | 字符串相等                | `[ "$a" = "$b" ]`   |
| `!=`         | 字符串不等                | `[ "$a" != "$b" ]`  |
| `<`          | 小于（字典序）              | `[ "$a" \< "$b" ]`  |
| `>`          | 大于（字典序）              | `[ "$a" \> "$b" ]`  |
| `-z`         | 字符串为空（长度为零）          | `[ -z "$a" ]`       |
| `-n`         | 字符串非空（长度非零）          | `[ -n "$a" ]`       |
## Makefile 补充
```
%：通配符，匹配任意非空字符串
%.o：目标模式，表示所有以 .o 结尾的文件
%.c：依赖模式，表示所有以 .c 结尾的文件
$<：自动变量，表示第一个依赖文件（即对应的 .c 文件）
$@：自动变量，表示目标文件（即 .o 文件）
$^  所有依赖文件    
$*  匹配%的部分
$?  比目标新的依赖文件
```
统一的编译模版
```bash
CC = gcc
%.o: %.c
	$(CC) -c $< -o $@
```
适用于如果前面有链接 `$(TARGET): main.o xxx.o` 不需要再手动写编译，直接写模版即可（甚至可以不用写）
`main.o : ../include(头文件目录)` 加上这行在模式规则基础上检查.h 文件的变化