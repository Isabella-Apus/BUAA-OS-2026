# 2021
## Exam
### Task 1
当前目录下有个 `dir` 目录，下有 6 个子目录，分别为 `dir0-dir5`，每个子目录又有 `labx_0-labx_5` 6 个文件，某个子目录下有 `lab0_x` 文件
要求：
1. 对于 `dir` 目录下，所有内容中含 `hello OS lab0` 的文件，按如下格式覆盖输出到 `lab0_exam.c` 中
2. 按如下格式将 `lab0_x` 文件的路径追加输出到 `lab0_exam.c` 中（注意不要输出 `./dir` 要输出 `dir`）
```
dir/dir0/lab0_0:1:hello OS lab0 hello
dir/dir0/lab0_1:1:hello OS lab0_exam
dir/dir1/lab0_x
```
--- 
解答
主要考察如何查找字符串 `grep` 及查找文件(夹) `find` 命令的使用
```bash
#!/bin/bash
grep -r -n "hello OS lab0" dir > lab0_exam.c
find dir -name lab0_x >> lab0_exam.c
sed -i "s|^\./dir|dir|g" lab0_exam.c
```
进行替换 `sed -i "s/^\./dir/dir/g" lab0_exam.c`, `^` 代表仅匹配行首，`\.` 因为. 是通配符，需要通过 `\` 进行转义
用 `--exclude=filename` 来排除不参与的文件，如果 `sed` 中的内容有 `/` 要注意可以用 `|` 来进行分割否则可能报错
### Task 2
要求改写 lab 0 课下 `fibo` 的 `Makefile` 中的 `clean`，使得只删除 `main.o` 和 `fibo`，保留 `fibo.o`

--- 
解答
考查 rm 指令
```bash
clean:
	rm -f ./code/main.o ./fibo
```
避坑预警：写 `gcc $^ -o $@` 而不是 `gcc -o $@ $^`
## Extra
### Task 1
当前目录下有个 `programA.c` 文件，编写 `makefile`，使得 `make` 命令生成 `programA`，`make clean` 清除 `programA`

---
解答
考查 Makefile 的编写
```bash
programA: programA.c
	gcc programA.c -o programA
clean:
	rm programA
```
### Task 2
补全 `script.sh` 脚本，使得执行 `bash script.sh file`，能够将 `file` 文件第8行作为 `programA` 的 `stdin`，将结果覆盖输出到 `outputA` 文件中（file 可以是任意文件）

---
解答

```bash
sed -n '8p' "$1" | ./programA > outputA
```
避坑预警：
- 这里 `$1` 加上双引号，是为了 1. 处理带空格的文件名，防止替换后被拆开解析，2. 防止通配符问题，如文件名为 `*` 不加引号时代表所有文件
- 一定要写 `./programA` 不能写 `| programA` 否则会被理解成指令

Task 3 暂无（与 sed 替换指令相关）

# 2022
## Exam
### Task 1
1. 将同目录下的 `hello_os.c` 编译为 `hello_os.o`，注意，仅编译但不连接
2. 用 make clean 命令把编译出来的 `hello_os.o` 清除
---
解答
```bash
.PHONY: clean
hello_os.o: hello_os.c
	gcc -c hello_os.c -o hello_os.o
clean:
	rm -f hello_os.o
```
### Task 2
要求：创建 `lab0-exam.sh` 完成以下功能：
1. `#!/bin/bash` 后的第一行为 make 指令，调用前文所写的 Makefile 创建 `hello_os.o`
2. 在 `lab0-exam.sh` 文件同目录下创建一个 `hello_os` 的空文件
3. 在 `lab0-exam.sh` 文件同目录下创建一个 `hello_os_dir` 的目录
4. 将第一步的 make 命令创建的 `hello_os.o` 复制到 `hello_os_dir` 文件夹内
5. 再复制一份 `hello_os.o` 文件到 `hello_os_dir` 文件夹内，并将其命名为 `hello_os` (此时 `hello_os_dir` 中应有 `hello_os.o` 和 `hello_os` 两个文件)
6. 清除和 `lab0-exam.sh` 文件同目录下的 `hello_os.o` (第一步 make 出来的)
7. 往 `hello_os.txt` 中输出 `hello_os.c` 中所有包含 `“os_hello”` (区分大小写) 的行的 `os_hello` 以左的内容，如果一行出现多个，则输出第一次出现以左的部分。如第五行有 `“int os_hello=5”`，则要输出“int ”，注意引号内有一空格，如果左侧无内容，也要输出换行符
---
解答
```bash
#!/bin/bash
make
touch hello_os
mkdir hello_os_dir
cp hello_os.o hello_os_dir/
cp hello_os.o hello_os_dir/hello_os
rm -f hello_os.o
sed -n '/os_hello/ s/os_hello.*//p' hello_os.c > hello_os.txt
# awk -F 'os_hello' '/os_hello/ {print $1$}' hello_os.c > hello_os.txt
```
避坑指南：sed 中-n 和 p 要同时使用，`.*` 代表右边的所有内容
## Extra
### Task 1
创建一个 `guess_number.sh` 的脚本文件，`./guess_number.sh path n`，第一个参数 `path` 代表要去猜数的文件的地址，第二个参数 n 代表后面要去猜数的字符串长度
要求：把 path 所表示的文件内所有的字符问号 `?` 去除，并输出到 `input.txt` 中

---
解答
```bash
sed 's/?//g' $1 > input.txt
```
避坑指南：如果加了-i 就只会改原文件不会输出到 input 中
### Task 2
判断 `input.txt` 中是否存在字符串 `“legal”`，如果有，在 `input.txt` 后追加一行"yes", 如果不存在，则 sh 文件直接停止运行

---
解答
```bash
grep -q "legal" input.txt # -q是静默模式，不会输出到屏幕上
if [ $? -eq 0 ]
then
	echo "yes" >> input.txt
else
	exit 0
fi
```
避坑预警：`grep` 的三种返回状态：返回 `0` 至少找到了一处匹配，返回 `1` 文件存在但完全没有匹配的内容，返回 `2` 出错（如文件不存在）

### Task 3
`input.txt` 中第一行会有一个长度为 n 的纯 0/1 串，其中保证只有一个 1，需要输出这个字符串的第几位为 1（字符串编号从 1 开始），并追加到 `input.txt` 中 (最后不需要输出换行符)

---
解答
```bash
sum=0
for s in $(cat input.txt)
do
	while [ $sum -lt $2 ]
	do
		if [ "${s:$sum:1}" -eq '1' ]
		then
			((sum++))
			echo -n ${sum} >> input.txt
			exit 0
		fi
		((sum++))
	done 
done
```
提示：`for s in $(cat input)` 可以枚举 input 所表示的地址的文件的每一行的内容，并把字符串内容赋值给 s，`${s:a:b}` 表示返回字符串 s 从位置 a 开始 （下标从 0 开始计算），往后连续 b 位（包括第 a 位本身）的字符串

避坑预警：
1.  `while` 和 `if` 与 `[` 之间也要有空格
2. `echo` 后面不能直接跟着(()) 的计算，需要 `$(())` 才是返回运算后的结果
3. 自动获取字符串长度 `${#s}`
4. 只读取第一行的方式 `read -r s < input.txt` 或者 `s=$(sed -n '1p' input.txt)`

# 2023 (题目根据代码猜测)
## Exam
### Task 1
写一个 Makefile，`make` 编译并链接 `test.c`，`make run` 运行 `test`，`make clean` 清除可执行文件 `test`

---
解答
```bash
.PHONY: run clean
test: test.c
	gcc test.c -o test
run: test
	./test
clean:
	rm -f test
```
### Task 2
编写 `exam.sh`
1. 创建 `mydir` 文件夹
2. 为 `mydir` 文件夹赋权限 `rwxrwxrwx`
3. 将“2023”覆盖写入 `myfile` 文件
4. 将 `moveme` 文件移动到 `mydir` 文件夹中
5. 复制 `copyme` 文件到 `mydir` 文件夹中，命名为 `copied`
6. 输出 `readme` 文件的内容
7. 将 `bad.c` 的报错信息覆盖输出到 `err.txt` 中
8. 当 `exam.sh` 有参数 `n` 时，在 `gen` 文件夹中创建 `1.txt` 到 `n.txt`，如果没有参数，则在 `gen` 文件夹中创建 `1.txt` 到 `10.txt`

---
解答
```bash
#!/bin/bash
mkdir mydir
chmod 777 mydir
echo 2023 > myfile
mv moveme ./mydir/
cp copyme ./mydir/copied
cat readme
gcc bad.c 2>err.txt
if [ $# -eq 0 ]
then
	n=10
else
	n=$1
fi
mkdir gen
for ((i=1; i<=n;i++))
do
	touch "./gen/${i}.txt"
done
```
避坑预警：
```bash
n=10
while [ $n -gt 0  ]
do
    echo $n
    let n=n-1
done
```
提交到评测机上会报错，因为
1. 在 let 语句中，如果=右边的结果变成小于或等于 0 的数，那么该 let 语句的返回值$? 的值就会变成 1；
2. 而在 bash 中，整个程序的返回值 `$?`=最后一条语句的返回值` $? `；
3. 且在评测机中一旦程序的返回值$? 为 1，它就认为这个程序报错了；
建议写成自增模式，或者 `n=$((n-1))`，或者后面加上 `exit 0`
## Extra
补充 `analyze.sh`，运行时 `bash analyze.sh [file] [command] [pattern]`，第一个参数是文件对象，第二个参数是后续的指令
1. 如果没有第二个参数时，输出 `file` 文件中带有 `WARN` 或 `ERROR` 的行到 `bug.txt` 文件中
2. 如果命令是 `--latest`，输出 `file` 文件的最后五行
3. 如果命令是 `--find`，则查找 `file` 文件中含有第三个参数 `pattern` 的行输出到以该参数命名的 txt 文件中
4. 如果命令是 `--diff`，判断第一个参数的文件和第三个参数的文件是否一致，如果相同输出 `same`，不相同输出 `different`
---
解答
```bash
#!/bin/bash
if [ $# -eq 1 ];
then
    # Your code here. (1/4)
    grep -E "WARN|ERROR" $1 >bug.txt

else
    case $2 in
    "--latest")
        # Your code here. (2/4)
		tail -n 5 $1
    ;;
    "--find")
        # Your code here. (3/4)
		grep "$3" $1 > $3.txt
    ;;
    "--diff")
        # Your code here. (4/4)
		diff --brief $1 $3 >/dev/null
		if [ $? -eq 0 ];then
			echo same
		else
			echo different
		fi
    ;;
    esac
fi
```
提示：
-  `diff` 的 `--brief` 是简要模式，只会输出两个文件是否一样，不会输出具体哪行改变。
- `>/dev/null` 重定向到“黑洞”，会把输出转发到一个文件中，不会在屏幕上显示，会返回一个退出状态码保存在 `$?` 中，用于后续 if 的判断。
- 退出状态码为 0 表示两个文件内容完全相同，返回 1 表示两个文件内容存在差异，返回 2 表示出错（如其中一个文件不存在）
# 2024（题目猜测）
## Exam
### Task 1
写一个 Makefile，`make` 编译并链接 `hello.c`，`make run` 运行 `hello`，`make clean` 清除可执行文件 `hello`

---
```bash
.PHONY: run clean
hello:hello.c
	gcc -o hello hello.c
run:
	./hello
clean:
	rm -rf hello
```
### Task 2
编写 `exam.sh`
1. 创建 `test` 文件夹
2. 将 `code` 文件夹中的内容复制到 `test` 文件夹中
3. 输出 `code` 文件夹中 `14.c` 文件的内容
4. 编译所有 `/test/code` 文件夹中的 `0.c` 到 `15.c` 文件，输出对应的 `.o` 至该文件夹中，只编译不连接
5. 链接所有 `.o` 文件生成可执行文件 `hello`，保存在 `test` 文件夹中
6. 执行可执行文件 `hello`，将报错信息覆盖输出至 `err.txt` 中
7. 将 `test` 文件夹中的 `err.txt` 文件移动到父文件夹中
8. 为 `err.txt` 设定权限 `rw-r-xr-x`
9. 如果有两个参数的话，从 `err.txt` 文件中提取第一个参数和第二个参数之和的一行，将其输出到标准错误（stderr）中，如果缺少任一参数，则默认为 1，如果不带参数则输出第二行(即 1+1)
---
解答
```bash
#!/bin/bash
mkdir test
cp -r code test/
cat code/14.c
for i in {0..15}
do
	gcc -c ./test/code/$i.c -o ./test/code/$i.o
done
gcc ./test/code/*.o -o ./test/hello
./test/hello 2> ./test/err.txt
mv ./test/err.txt .
chmod 655 err.txt
sed -n "$[${1:-1}+${2:-1}]p" err.txt >&2
```
提示：`$[]` 表示数值计算并返回值，`${}` 取变量的值，`:-` 表示取默认值，`>&2` 表示输出到标准错误流
## Extra
补充 `handle-ps.sh`，满足以下要求：
1. 当用户指定 `-s` 选项时，对文件内容按如下规则进行排序，首先按优先级（第 4 列）进行数值降序排序，如果优先级相同，则按进程 ID（第 2 列）进行数值升序排序
2. 当用户指定 `-q <CMD>` 时，从文件中筛选出包含指定指令的进程，输出匹配到的完整行
3. 当用户指定 `-p <PID>` 时，从该进程开始，向上回溯其所有的祖先进程 ID，即根据当前 PID 在文件中查找对应的 PPID（第 3 列）打印该 PPID，再将该 PPID 作为新的当前 PID 继续向上查找，直到找到 PPID 为 0 时终止
---
```bash
#!/bin/bash

FILE=""
CMD=""
PID=""
SORT=false

function usage() {
    echo "USAGE:"
    echo "  ./handle-ps.sh -f <filename> [-s] [-q <CMD>] [-p <PID>]"
    echo "OPTIONS:"
    echo "  -f: input file"
    echo "  -s: sort by priority and pid"
    echo "  -q: query processes with queried command"
    echo "  -p: get process's ancestors"
}

while getopts "f:q:p:sh" opt; do
    case $opt in
        f) FILE=${OPTARG} ;;
        q) CMD=${OPTARG} ;;
        p) PID=${OPTARG} ;;
        s) SORT=true ;;
        h) usage; exit 0 ;;
        ?) usage; exit 1 ;;
    esac
done

if [ -z $FILE ]; then
    usage
    exit 1
fi

# You can remove ":" after finishing.
if $SORT; then
    # Your code here. (1/3)
    sort -k4nr -k2n $FILE
elif [ ! -z "$CMD" ]; then
    # Your code here. (2/3)
    grep "$CMD" "$FILE"
    # awk "/$CMD/"'{print $0}' $FILE
elif [ ! -z $PID ]; then
    # Your code here. (3/3)
    PARENT=$PID
    while [ $PARENT -ne 0 ]; do
	    PARENT=`awk -v p=$PARENT '{if ($2 == p) { print $3 }}' $FILE`
	    echo $PARENT
    done
else
    usage
    exit 1
fi
```
提示：
1. `sort` 命令，`-k数字` 按第几列排序，`-k数字n` 按第几列的数字大小排序，`-r` 逆序排序
2. `awk` 可以将每一行切分成 `$1,$2,$3` 可以精准匹配到第几列是某值(`grep` 无法做到)，`-v` 是传参必用
# 2025
## Exam
![[Lab0往年题-1.jpg]]
![[Lab0往年题-2.jpg]]

---
解答
```bash
# exam_1.sh
mkdir result
cd result
mkdir code
mkdir backup
# exam_2.sh
grep "hello" origin/basic.c
#exam_3.sh
mv origin/basic.c result/
#exam_4.sh
cp -r origin/code result/backup/
#exam_5.sh
for i in {0..20}
do
	sed "s/REPLACE/$i/g" origin/code/$i.c > result/code/$i.c
done
#exam_6.sh
gcc result/code/*.c -o result/verify
#exam_7.sh
./result/verify 2>> stderr.txt
#exam_8.sh
chmod 440 stderr.txt
#exam_9.sh
if [ $# -eq 0 ]
then
	cat stderr.txt
elif [ $# -eq 1 ]
then
	sed -n "$1,$ p" stderr.txt
else
	sed -n "$1, $(($2-1))p" stderr.txt
fi
```
避坑预警：
- `sed` 替换的字符串不需要加引号直接写就行，一定注意只有 `-i` 才会该文件本身，尾行用 `$` 表示
- 条件或循环语句中，`if` 和 `[` 之间有空格，`[]` 与内部语句之间有空格
## Extra
![[Lab0往年题-3.jpg]]
![[Lab0往年题-4.jpg]]
![[Lab0往年题-5.jpg]]
![[Lab0往年题-6.jpg]]

---
解答
```bash
# genCode.sh
mkdir -p codeSet
for file in $(ls ./code/*.sy)
do
	name=$(basename "$file" .sy)
	sed -e '1i#include"include/libsy.h"' -e 's/getInt/getint/g' "$file" > "codeSet/${name}.c"
done

# selectCode.sh
if [ -f testfile.c ]
then
	rm -f testfile.c
fi
ln -s "codeSet/$1.c" testfile.c
gcc -I./include/ testfile.c -o test.out

# selectData.sh
mkdir -p dataSet
for file in $(ls ./data/)
do
	if [[ "$1" == 'all' ]]
	then
		cp "./data/$file" ./dataSet
	elif [[ $(echo "$file" | cut -d '_' -f 1 ) == "$1" ]]
	then
		cp ./data/$file ./dataSet
	fi
done

# testProgram.sh
mkdir -p output
> testRes.txt
flag=1
for file in dataSet/*.in
do
	name=$(basename "$file" .in)
	./test.out < "$file" > "dataSet/${name}.out"
	if [ diff --brief "output/$name.out" "dataSet/$name.out" >/dev/null ]
	then
		echo "$name 1" >> testRes.txt
	else
		echo "$name 0" >> testRes.txt
		flag=0
	fi
done
if [ $flag -eq 1 ]
then
	sed -i "1i1" testRes.txt
else
	sed -i "1i0" testRes.txt
fi

# viewData.sh
if [ "$1" = "focus" ]
then
	head -n 1 testRes.txt
	sed '1d' testRes.txt | sort -k2n -k1r
elif [ "$1" = "wrong" ]
then
	sed '1d' testRes.txt | awk '$2 == 0' | sort -k1r
else
	sed '1d' testRes.txt | grep "$2"
```
提示
- 软链接 `ln -s [源文件或目录] [软链接文件或目录]` 创建完成后，软链接文件可以像正常文件一样使用
- For 循环遍历目录下的文件 `for file in $(ls dir/)` 或 `for file in dir/` 或 `for file in $(find ./code -name "*.sy")`
- `basename $file` 剥离路径，会把前面的目录部分全部删掉，只返回最后的文件名，`basename $file 后缀` 剥离路径的基础上会把匹配的后缀也删掉，`-a` 处理多个路径，`-s` 指定要删除的后缀
避坑预警
- 注意 for 循环的不同写法，导致 `$file` 内容不同

| 循环写法                            | `$file` 的内容   |
| ------------------------------- | ------------- |
| `for file in ./code/*.sh`       | `./code/a.sh` |
| `for file in $(ls ./code/*.sh)` | `./code/a.sh` |
| `for file in $(ls ./code)`      | `a.sh`        |
- `sed '1i#include <stdio.h>; s/getInt/getint/g'` 这里不能这么写，因为 1 i 不知道分号是分隔符，会把后面都当成一个整体，需要用 `-e` 来分开
- `mkdir` 的 `-p` 保护模式，如果文件夹已经存在不会报错
- 判断两个**字符串**是否相同的方式：`[ "$a" = "$b" ]` 或 `[[ $a == $b ]]` 或 `[[ $a = $b ]]` 或 `test "$a" = "$b"`
- `cut $file` 是分割文件内部的内容，需要 `echo "$file" | cut -d '_' -f ` 才是分割文件名
- 清空一个文件：`> filename` 或 `: filename` 或 `true filename` 或 `/dev/null > filename`
- 跳过第一行
	- `sed '1d' filename |` 删除第一行之后传入给后面的管道
	- `awk 'NR > 1 &&'` 要求当前行号大于 1
	- 要注意 `awk` 如果发现某一行没有要求找的第 n 列，会认为空等于 0，可能影响后续判断
# 2026
## Exam
补充完整 `Makefile`
- `casegen`：编译生成 `casegen`
- `ver1`：使用共同依赖和 `calc1.c`，编译生成 `ver1`
- `ver2`：使用共同依赖和 `calc2.c`，编译生成 `ver2`
- `all`：编译 `casegen` 和 `ver1` 和 `ver2`
- `run`：执行 `casegen` 获取输入，再执行 `ver1`、`ver2` 获取输出
```
casegen <case_num> <input_file>
ver1 <input_file>
ver2 <input_file>
```
- `clean`：清理所有可执行文件和后缀为 `.txt` 的文件
- `.PHONY` 标识 `run` 和 `clean` 不是结果文件
---
AC 代码（有TODO 处为考试时需要填写代码的地方）
```bash
include makefile.inc
COMMON_FILE = main.c post_calc.c common.h
run: casegen ver1 ver2
# TODO: fill the remaining commands
	./casegen $(CASE_NUM) $(INPUT_FILE)
	./ver1 $(INPUT_FILE)
	./ver2 $(INPUT_FILE)
# TIPS: casegen, instead of casegen.c , is one of the dependencies, why?
all: casegen ver1 ver2 # TODO: fill the remaining dependency
ver1: $(COMMON_FILE) calc1.c # TODO: fill the remaining dependency
	gcc $(COMMON_FILE) calc1.c -o ver1
# TODO: fill the remaining commands
ver2: $(COMMON_FILE) calc2.c
	gcc $(COMMON_FILE) calc2.c -o ver2
# TODO: fill the remaining dependency
# TODO: fill the remaining commands
casegen: casegen.c 
	gcc casegen.c -o casegen
clean:
	rm -f casegen
	rm -f ver1
	rm -f ver2
	rm -f *.txt
# TODO: fill the clean command
# TODO: setup PHONY rules
.PHONY: clean run
```
## Extra
补充完整 `analyze.sh`，运行时 `analyze.sh [data]`
整体文件结构为，主目录下有 logs 文件夹，logs 文件夹中有以日期命名的子文件夹，每个子文件夹中都有 `access.log` 和 `error.log` 两个文件
1. 若日期未给出，打印字符串为 `analyze.sh:No date provided` 并退出
2. 新建根目录 `reports`, 与 `logs` 同级，新建所有目录的权限为 `rwxrwxr-x`，新建所有普通文件的权限为 `rw-rw-r--`
3. 输出指定日期错误日志中含‘ERROR’的行，保存到 `reports/日期/error.log`，没有则不建立这个 `error.log` 文件
4. 将 `access.log` 中所有的 `/127.0.0.1` 替换成 `/localhost`，全文保存到 `reports/日期/access.log`，不更改原文件
5. 统计 `access.log` 中每个 IP 地址（原文件第一列）总请求次数，将结果从高到低排序，保存到 `reports/日期/summary.txt`，格式为 `IP地址 总访问次数`
---
AC 代码（仅给出可 AC 的代码，还有更好的方法待探索）
```bash
#!/bin/bash
if [ $# -eq 0 ]
then
	echo "analyze.sh: No date provided" 
	exit 0
fi
DATE=$1
error_src=./logs/$1/error.log
access_src=./logs/$1/access.log
error_dst=./reports/$1/error.log
access_dst=./reports/$1/access.log
summary_dst=./reports/$1/summary.txt
mkdir -p ./reports/$1
grep -q  "ERROR" ${error_src}
if [ $? -eq 0 ]
then
	touch ${error_dst}
	grep "ERROR" ${error_src} > ${error_dst}
	chmod 664 ${error_dst}
fi
touch ${access_dst}
sed 's|/127\.0\.0\.1|/localhost|g' ${access_src} > ${access_dst}
awk -F' ' '{ print $1 }' ./logs/$1/access.log | sort -n | uniq -c | sort -k 1 -n -r | awk -F' ' '{print $2,$1 }' > ./reports/$1/summary.txt  
chmod 775 ./reports
chmod 775 ./reports/$1
chmod 664 ./reports/$1/access.log
chmod 664 ./reports/$1/*.txt
exit 0
```