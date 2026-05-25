#include "USER.h"
char* extractDeepestData(char* input, const char* startSymbol, const char* endSymbol, int nth)
{
    int currentDepth = 0, maxDepth = 0, nthCount = 0;
    //const char* deepestStart = NULL;
    const char* segmentStart = NULL;
    size_t startLen = strlen(startSymbol), endLen = strlen(endSymbol);
    const char* ptr = input;

    // 首先确定最大深度 maxDepth
    while (*ptr)
    {
        if (strncmp(ptr, startSymbol, startLen) == 0)
        {
            currentDepth++;
            if (currentDepth > maxDepth)
            {
                maxDepth = currentDepth;
            }
            ptr += startLen;
        }
        else if (strncmp(ptr, endSymbol, endLen) == 0)
        {
            currentDepth--;
            ptr += endLen;
        }
        else
        {
            ptr++;
        }
    }

    // 重置必要的变量并从头再次解析以提取指定的第 nth 最深段落
    currentDepth = 0;
    ptr = input;
    while (*ptr)
    {
        if (strncmp(ptr, startSymbol, startLen) == 0)
        {
            currentDepth++;
            if (currentDepth == maxDepth)
            {
                segmentStart = ptr + startLen;  // 记录当前最深段开始位置
            }
            ptr += startLen;
        }
        else if (strncmp(ptr, endSymbol, endLen) == 0)
        {
            if (currentDepth == maxDepth && segmentStart)
            {
                nthCount++;
                if (nthCount == nth)
                {
                    int len = ptr - segmentStart;
                    char* result = (char*) malloc(len + 1);
                    if (result)
                    {
                        strncpy(result, segmentStart, len);
                        result[len] = '\0';
                        return result;
                    }
                    return NULL;
                }
            }
            currentDepth--;
            ptr += endLen;
        }
        else
        {
            ptr++;
        }
    }

    return NULL;
}

/*



 strstr

 char *strstr(const char *str1, const char *str2);
 功能：判断字符串str2是否是str1的子串。

 参数
 str1 - 要查找的字符串或字符串指针
 str2 - 要查找的子串

 返回值
 函数返回str2在str1中首次出现的地址；否则，返回NULL。


 */

void Get_NumAndOper(char *input, char *output)
{
    while (*input != '\0')
    {
        if (isdigit(*input) || *input == '+' || *input == '-' || *input == '*' || *input == '/')
        {
            *output++ = *input;
        }
        input++;
    }
    *output = '\n';
}

// 定义运算符的优先级
int getPriority(char op)
{
    if (op == '+' || op == '-')
    {
        return 1;
    }
    else if (op == '*' || op == '/' || op == '%')
    {
        return 2;
    }
    else if (op == '^')
    {
        return 3;
    }
    else if (op == '&' || op == '|')
    {
        return 4;
    }
    else if (op == '!')
    {
        return 5;
    }
    else
    {
        return 0; // 非法运算符
    }
}

// 执行两个数字的运算
double applyOperator(double a, double b, char op)
{
    switch (op)
    {
    case '+':
        return a + b;
    case '-':
        return a - b;
    case '*':
        return a * b;
    case '/':
        if (b != 0)
        {
            return a / b;
        }
        else
        {
            rt_kprintf("Error: Division by zero\n");
        }
    case '%':
        if (b != 0)
        {
            return fmod(a, b);
        }
        else
        {
            rt_kprintf("Error: Division by zero\n");
        }
    case '^':
        return pow(a, b);
    case '&':
        return (int) a & (int) b;
    case '|':
        return (int) a | (int) b;
    case '!':
        return !a;
    default:
        rt_kprintf("Error: Invalid operator\n");

    }
    return 0;
}

// 计算表达式的函数
double evaluateExpression(char *expr)
{
    int len = strlen(expr);
    double numbers[len];
    char operators[len];
    int numIndex = 0, opIndex = 0;

    for (int i = 0; i < len; ++i)
    {
        if (isdigit(expr[i]))
        {
            double num = strtod(expr + i, NULL);
            numbers[numIndex++] = num;
            while (i < len && (isdigit(expr[i]) || expr[i] == '.'))
            {
                ++i;
            }
            --i;
        }
        else if (expr[i] == '(')
        {
            operators[opIndex++] = expr[i];
        }
        else if (expr[i] == ')')
        {
            while (opIndex > 0 && operators[opIndex - 1] != '(')
            {
                double b = numbers[--numIndex];
                double a = numbers[--numIndex];
                char op = operators[--opIndex];
                numbers[numIndex++] = applyOperator(a, b, op);
            }
            --opIndex; // 弹出左括号
        }
        else if (expr[i] == '+' || expr[i] == '-' || expr[i] == '*' || expr[i] == '/' || expr[i] == '%'
                || expr[i] == '^' || expr[i] == '&' || expr[i] == '|' || expr[i] == '!')
        {
            while (opIndex > 0 && getPriority(operators[opIndex - 1]) >= getPriority(expr[i]))
            {
                double b = numbers[--numIndex];
                double a = numbers[--numIndex];
                char op = operators[--opIndex];
                numbers[numIndex++] = applyOperator(a, b, op);
            }
            operators[opIndex++] = expr[i];
        }
    }

    while (opIndex > 0)
    {
        double b = numbers[--numIndex];
        double a = numbers[--numIndex];
        char op = operators[--opIndex];
        numbers[numIndex++] = applyOperator(a, b, op);
    }

    return numbers[0];
}

void GET_valid_RFID(char *RFID, char *output)
{
    char len = strlen(RFID);
    for (int i = 0; i < len; i++)
    {
        if (RFID[i] == '|')
        {
            if (RFID[i - 1] == '6' && RFID[i - 2] == 'D' && RFID[i - 5] == '4' && RFID[i - 6] == 'B') //找到有效RFID
            {

                for (int j = 6, k = 0; j != 0; j--, k++)
                {
                    output[k] = RFID[i - j];
                    if (j - 1 == 0) //判断获取最后两位
                    {
                        output[k + 1] = RFID[i + 1];
                        output[k + 2] = RFID[i + 2];
                    }
                }

            }
        }
    }

}

void extract_chars(const char *input, char *result)
{
    int j = 0;  // 结果数组的索引

    for (int i = 0; input[i] != '\0'; i++)
    {
        if (isupper(input[i]) || isdigit(input[i]))
        {
            result[j++] = input[i];
        }
    }
    result[j] = '\0';  // 添加字符串结束符
}

char transform_char(char ch)
{
    if (isdigit(ch))
    {
        // 数字直接返回
        return ch;
    }
    else if (isalpha(ch)) //判断字母
    {
        if (isupper(ch)) //判断大写字母
        {
            // 大写字母向后移动一个字母，Z特殊处理为a
            return ch == 'Z' ? 'a' : tolower(ch + 1);
        }
        else
        {
            // 小写字母按照指定映射转换
            switch (ch)
            {
            case 'a':
            case 'b':
            case 'c':
                return '2';
            case 'd':
            case 'e':
            case 'f':
                return '3';
            case 'g':
            case 'h':
            case 'i':
                return '4';
            case 'l':
            case 'm':
            case 'n':
                return '5';
            case 'o':
            case 'p':
            case 'q':
                return '6';
            case 'r':
            case 's':
            case 't':
                return '7';
            case 'u':
            case 'v':
            case 'w':
                return '8';
            case 'x':
            case 'y':
            case 'z':
                return '9';
            default:
                // 其他字母不变
                return ch;
            }
        }
    }
    return ch; // 其他情况，直接返回原字符
}

void transform_string(char *input, char *output)
{
    int i = 0;
    while (input[i] != '\0')
    {
        output[i] = transform_char(input[i]);
        i++;
    }
    // output[i] = '\0'; // 确保输出字符串正确终结
}

////////////////////////////////////////////////////////////
// 函数用于合并两个字符串，其中一个包含数字，另一个包含符号
void merge_strings(char *numbers, char *symbols, char *result)
{
    int num_len = strlen(numbers);
    int sym_len = strlen(symbols);
    int i = 0, j = 0, k = 0;

    while (i < num_len && j < sym_len)
    {
        // 添加数字到结果字符串
        result[k++] = numbers[i++];
        // 添加符号到结果字符串
        result[k++] = symbols[j++];
    }

    // 如果数字比符号多，添加剩余的数字
    while (i < num_len)
    {
        result[k++] = numbers[i++];
    }

    // 结尾添加字符串结束符
    result[k] = '\0';
}

//提取数字
void Get_Number(char*p, char*relust)
{
    int count = 0;
    char len = strlen(p);

    for (int i = 0; i < len; i++)
    {
        if (p[i] >= '0' && p[i] <= '9')
        {
            relust[count++] = p[i];
        }
    }
    relust[count] = '\0'; //结尾加上字符串结束符
}

//提取运算符

void Get_Oper(char*p, char*relust)
{
    int count = 0;
    char len = strlen(p);

    for (int i = 0; i < len; i++)
    {
        if (p[i] == '+' || p[i] == '-' || p[i] == '*' || p[i] == '/')
        {
            relust[count] = p[i];
            count++;
        }
    }
    relust[count] = '\0';
}

//针对4.24第5题特殊写

//返回绝对值
int Retu_abs_value(char * p1, char*p2)
{
    char result[100];  // 保存字符串融合之后的结果
    char str1[20] = { 0 }; // 保存运算符
    char str2[20] = { 0 }; // 保存数字
    int Num_relust = 0;

    // 使用 strchr() 检查字符 是否在 str 中
    char *ptr1 = strchr(p1, '+');
    char *ptr2 = strchr(p1, '-');
    char *ptr3 = strchr(p1, '*');
    char *ptr4 = strchr(p1, '/');

    if (ptr1 != NULL || ptr2 != NULL || ptr3 != NULL || ptr4 != NULL)
    {
        Get_Oper(p1, str1);
        Get_Number(p2, str2);
    }
    else
    {
        Get_Oper(p2, str1);
        Get_Number(p1, str2);
    }

    //字符串拼接 参数1为数字，参数2为运算符
    merge_strings(str2, str1, result);

    Num_relust = (int) evaluateExpression(result);

    return abs(Num_relust);

}

/////////////////////////////////////////////////////////////////////////////////////////////////

//////////////////////
/// 4.25 读RFID3

int prime_number(int data)
{
    int i, k;
    k = sqrt(data);
    for (i = 2; i <= k; i++)
        if (data % i == 0)
            break;
    if (i <= k)
        return 0;
    return 1;
}

int mod(long long a, long long b, long long c)
{
    int sum = 1;
    a = a % c;
    while (b)
    {

        if (b & 1) //如果b为奇数,那么结果就应该乘上一个a
            sum = (sum * a) % c;
        a = (a * a) % c; //这里就是相当于把指数b不断分解,进而降低规模
        b = b >> 1; //就是除2
    }
    return sum;
}

int factorize(int n, int** arr)
{
    int capacity = 10;  // 初始数组容量
    *arr = (int*) malloc(capacity * sizeof(int));
    if (*arr == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        return -1;  // 内存分配失败
    }

    int count = 0;  // 质因数的数量

    // 分解2的因数
    while (n % 2 == 0)
    {
        (*arr)[count++] = 2;
        n /= 2;
        if (count == capacity)
        {
            capacity *= 2;
            *arr = (int*) realloc(*arr, capacity * sizeof(int));
            if (*arr == NULL)
            {
                fprintf(stderr, "Memory reallocation failed\n");
                return -1;
            }
        }
    }

    // 分解奇数质因数
    for (int i = 3; i <= sqrt(n); i += 2)
    {
        while (n % i == 0)
        {
            (*arr)[count++] = i;
            n /= i;
            if (count == capacity)
            {
                capacity *= 2;
                *arr = (int*) realloc(*arr, capacity * sizeof(int));
                if (*arr == NULL)
                {
                    fprintf(stderr, "Memory reallocation failed\n");
                    return -1;
                }
            }
        }
    }

    // 如果n是一个大于1的质数
    if (n > 1)
    {
        (*arr)[count++] = n;
        if (count >= capacity)
        {
            capacity *= 2;
            *arr = (int*) realloc(*arr, capacity * sizeof(int));
            if (*arr == NULL)
            {
                fprintf(stderr, "Memory reallocation failed\n");
                return -1;
            }
        }
    }

    return count;  // 返回质因数的个数
}

//提取字母
int Get_letter(char* input, char* output)
{
    int i = 0, j = 0;  // i 用于输入字符串索引，j 用于输出字符串索引
    int count = 0;
    while (input[i] != '\0')
    {
        if (isalpha(input[i]))
        {  // 检查字符是否为字母
            output[j++] = input[i];  // 是字母则添加到输出字符串
            count++;
        }
        i++;
    }
    output[j] = '\0';  // 确保输出字符串正确结束
    return count;
}

//冒泡排序 数字
void bubbleSort(int arr[], int n, int ascending)
{
    for (int i = 0; i < n - 1; i++)
    {
        for (int j = 0; j < ((n - 1) - i); j++)
        {
            if ((ascending && arr[j] > arr[j + 1]) || (!ascending && arr[j] < arr[j + 1]))
            {
                // 交换arr[j]和arr[j+1]
                int temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

//// 判断一个数是否为质数
//bool is_prime(int num) {
//    if (num <= 1) {
//        return false;
//    }
//    for (int i = 2; i * i <= num; i++) {
//        if (num % i == 0) {
//            return false;
//        }
//    }
//    return true;
//}

// 查找数组中不同质数的个数
int count_unique_primes(int *arr, int length)
{
    // 定义一个数组来存储已经找到的质数
    int found_primes[1000] = { 0 };
    int prime_count = 0;

    // 遍历数组
    for (int i = 0; i < length; i++)
    {
        int num = arr[i];
        // 判断当前数是否为质数
        if (is_prime(num))
        {
            // 检查该质数是否已经被找到过
            bool found = false;
            for (int j = 0; j < prime_count; j++)
            {
                if (found_primes[j] == num)
                {
                    found = true;
                    break;
                }
            }
            // 如果质数没有被找到过，则将其添加到 found_primes 数组中
            if (!found)
            {
                found_primes[prime_count++] = num;
            }
        }
    }

    // 返回不同质数的个数
    return prime_count;
}

//////////////////////////////////////////////////////////

int RFID3_4_25(char*str1)
{
    char str2[20] = { 0 };  //output

    int q = 0, p = 0, n = 0, P = 0, C = 0, e = 0;
    int* factors = NULL;
    int arr_prime[20] = { 0 };
    int len_prime = 0;
    int result = 0;
    int length_factors = 0;

    int len_letter = Get_letter(str1, str2);
    P = str2[len_letter - 1];

    for (int i = 0, j = 0; i < len_letter; i++)
    {
        if (prime_number(str2[i]))
        {
            arr_prime[j++] = str2[i];
            len_prime++;
        }
    }

    bubbleSort(arr_prime, len_prime, 1);

    p = arr_prime[0];
    q = arr_prime[1];

    n = q * p;

    e = 37;

    C = mod(P, e, n);

    factorize(C, &factors);  //该函数有一个返回值为质因数个数

    length_factors = sizeof(factors) / sizeof(factors[0]);
    // 调用函数并输出结果
    result = count_unique_primes(factors, length_factors);

    printf("数组中有 %d 个不同的质数\n", result);

    free(factors);  // 释放分配的内存

    return result;

}
///////////////////////////////////////////////////////////////////////////////////

/**
 *                                                  Base Function
 *   *******************************************************************************************************************|
 * */

/**
 * 十进制转十六进制
 */
int to_hex(int dec)
{
    int sum = 0, i;
    for (i = 0; dec > 0; i++)
    {
        sum |= ((dec % 10) << (4 * i));
        dec /= 10;
    }
    return sum;
}

/**
 * 十六进制转十进制
 */
int to_dec(int hex)
{
    int sum = 0, i, c = 1;
    for (i = 1; hex > 0; i++)
    {
        if (i >= 2)
        {
            c *= 10;
        }
        sum += (hex % 16) * c;
        hex /= 16;
    }
    return sum;
}

/**
 * 判断单个字符是否为大写字母
 */
int is_upper(const char asc)
{
    return asc >= 'A' && asc <= 'Z';
}

/**
 * 判断单个字符是否为小写字母
 */
int is_lower(const char asc)
{
    return asc >= 'a' && asc <= 'z';
}

/**
 * 判断单个字符是否为字符数字
 */
int is_number(const char asc)
{
    return asc >= '0' && asc <= '9';
}

/**
 * 判断单个字符是否为十六进制字符， A-F为大写
 */
int is_hex(const char chr)
{
    return is_number(chr) || (chr >= 'A' && chr <= 'F');
}

/**
 * 判断单个字符是否为特殊字符
 */
int is_symbol(const char asc)
{
    return (is_upper(asc) == 0) && (is_lower(asc) == 0) && (is_number(asc) == 0);
}

/**
 * 判断是否为闰年
 */
int is_leap_year(int year)
{
    if ((year % 4 == 0 && year % 4 != 0) || (year % 400 == 0))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}
//总和
int sumber(const char* str) {
    int num = 0;
    int i = 0;
    while (str[i] != '\0') {
        if (str[i] >= '0' && str[i] <= '9') {
            num = num * 10 + (str[i] - '0');
        }
        i++;
    }
    return num;
}

/*
 * *instring :要输入的字符串
 * instring :输入字符串的长度
 * *outstring :用于保存ASCII的地址（必须要大于等于7个字节）
 * */

char GetAscii(const char *instring, int len, char *outstring) {
    for(int i = 0,j = 0;i<len&& j < 6;i++){
        if(instring[i]  < 0xA0){
            if(isdigit(instring[i]) != 0||isalpha(instring[i]) != 0) //是数字或者字母
            {
                outstring[j++] =  instring[i];
                outstring[j] = '\0';
            }
        }
    }
    printf("StringData = %s\n",outstring);
      return 0;
}

/**
 * 判断整数n是否为质数
 */
int is_prime(int n)
{
    if (n <= 3)
    {
        return n > 1;
    }
    int s = sqrt(n);
    for (int i = 2; i <= s; i++)
    {
        if (n % i == 0)
        {
            return 0;
        }
    }
    return 1;
}

/**
 * 把[0~15范围]数字转换成对应的字符['0'~'9','A'~'F']
 * 返回转换结果
 */
char to_char(const int num)
{
    if (num < 10)
    {
        return num + '0';
    }
    else
    {
        return (num + 'A') - 10;
    }
}

/**
 * 把范围['0'~'9','A'~'F']的单个字符转换成对应的 0~15
 * 返回转换结果
 */
int to_number(const char asc)
{
    if (asc >= 'A' && asc <= 'F')
    {
        return asc - 'A' + 10;
    }
    else
    {
        return asc - '0';
    }
}

static int __normal_num(const char chr)
{
    switch (chr)
    {
    case 'I':
        return 1;
    case 'V':
        return 5;
    case 'X':
        return 10;
    case 'L':
        return 50;
    case 'C':
        return 100;
    case 'D':
        return 500;
    case 'M':
        return 1000;
    default:
        return 0;
    }
}

/**
 * 字符串罗马数字转换
 * 返回字符串罗马数字转换后的结果
 */
int to_normal_number(const char * __s)
{
    /*        Sheet            */
    char num_1 = 'I';
    char num_5 = 'V';
    char num_10 = 'X';
    char num_50 = 'L';
    char num_100 = 'C';
    char num_500 = 'D';
    char num_1000 = 'M';
    /*          End            */
    int i;
    int num = 0;
    int len = strlen(__s);
    for (i = 0; i < len;)
    {
        if (__s[i] == num_1)
        {
            if (__s[i + 1] == num_5 || __s[i + 1] == num_10)
            {
                num += __normal_num(__s[i + 1]) - __normal_num(__s[i]);
                i += 2;
            }
            else
            {
                num += __normal_num(__s[i]);
                i++;
            }
        }
        else if (__s[i] == num_10)
        {
            if (__s[i + 1] == num_50 || __s[i + 1] == num_100)
            {
                num += __normal_num(__s[i + 1]) - __normal_num(__s[i]);
                i += 2;
            }
            else
            {
                num += __normal_num(__s[i]);
                i++;
            }
        }
        else if (__s[i] == num_100)
        {
            if (__s[i + 1] == num_500 || __s[i + 1] == num_1000)
            {
                num += __normal_num(__s[i + 1]) - __normal_num(__s[i]);
                i += 2;
            }
            else
            {
                num += __normal_num(__s[i]);
                i++;
            }
        }
        else
        {
            num += __normal_num(__s[i]);
            i++;
        }
    }
    return num;
}
//
//
//// 定义运算符的优先级
//static int getPriority(const char op)
//{
//  if (op == '+' || op == '-')
//  {
//    return 1;
//  }
//  else if (op == '*' || op == '/' || op == '%')
//  {
//    return 2;
//  }
//  else if (op == '^')
//  {
//    return 3;
//  }
//  else if (op == '&' || op == '|')
//  {
//    return 4;
//  } else if (op == '!')
//  {
//    return 5;
//  }
//  else
//  {
//    return 0; // 非法运算符
//  }
//}
//
//// 执行两个数字的运算
//static float applyOperator(float a, float b, const char op)
//{
//  switch (op)
//  {
//    case '+': return a + b;
//    case '-': return a - b;
//    case '*': return a * b;
//    case '/':
//      if (b != 0)
//      {
//        return a / b;
//      }
//      else
//      {
//        return 0;
//      }
//    case '%':
//      if (b != 0)
//      {
//        return fmod(a, b);
//      }
//      else
//      {
//        return 0;
//      }
//    case '^': return (float)pow(a, b);
//    case '&': return (int)a & (int)b;
//    case '|': return (int)a | (int)b;
//    case '!': return !a;
//    default: return 0;
//  }
//}

/**
 * 字符串四则运算
 * 返回运算结果
 */
float str_operator(const char *expr)
{
    int len = strlen(expr);
    float numbers[len];
    float num = 0.0F, a = 0.0F, b = 0.0F;
    char op = ' ';
    char operators[len];
    int numIndex = 0, opIndex = 0;

    for (int i = 0; i < len; ++i)
    {
        if (is_number(expr[i]))
        {
            num = strtod(expr + i, NULL);
            numbers[numIndex++] = num;
            while (i < len && (is_number(expr[i]) || expr[i] == '.'))
            {
                ++i;
            }
            --i;
        }
        else if (expr[i] == '(')
        {
            operators[opIndex++] = expr[i];
        }
        else if (expr[i] == ')')
        {
            while (opIndex > 0 && operators[opIndex - 1] != '(')
            {
                b = numbers[--numIndex];
                a = numbers[--numIndex];
                op = operators[--opIndex];
                numbers[numIndex++] = applyOperator(a, b, op);
            }
            --opIndex; // 弹出左括号
        }
        else if (expr[i] == '+' || expr[i] == '-' || expr[i] == '*' || expr[i] == '/' || expr[i] == '%'
                || expr[i] == '^' || expr[i] == '&' || expr[i] == '|' || expr[i] == '!')
        {
            while (opIndex > 0 && getPriority(operators[opIndex - 1]) >= getPriority(expr[i]))
            {
                b = numbers[--numIndex];
                a = numbers[--numIndex];
                op = operators[--opIndex];
                numbers[numIndex++] = applyOperator(a, b, op);
            }
            operators[opIndex++] = expr[i];
        }
    }
    while (opIndex > 0)
    {
        b = numbers[--numIndex];
        a = numbers[--numIndex];
        op = operators[--opIndex];
        numbers[numIndex++] = applyOperator(a, b, op);
    }
    return numbers[0];
}

/**
 * 贪心算法求股票最大收益
 */
int maxProfit(int prices[], int n)
{
    if (n <= 1)
        return 0;
    int leftMax[n], rightMax[n];
    int minPrice = prices[0];
    int maxProfit = 0;
    leftMax[0] = 0;
    for (int i = 1; i < n; i++)
    {
        if (prices[i] < minPrice)
        {
            minPrice = prices[i];
        }
        maxProfit = prices[i] - minPrice;
        leftMax[i] = maxProfit > leftMax[i - 1] ? maxProfit : leftMax[i - 1];
    }
    int maxPrice = prices[n - 1];
    maxProfit = 0;
    rightMax[n - 1] = 0;
    for (int i = n - 2; i >= 0; i--)
    {
        if (prices[i] > maxPrice)
        {
            maxPrice = prices[i];
        }
        maxProfit = maxPrice - prices[i];
        rightMax[i] = maxProfit > rightMax[i + 1] ? maxProfit : rightMax[i + 1];
    }
    maxProfit = 0;
    for (int i = 0; i < n; i++)
    {
        maxProfit = maxProfit > leftMax[i] + rightMax[i] ? maxProfit : leftMax[i] + rightMax[i];
    }
    return maxProfit;
}

/**
 * 字串转换对应base64码
 */
int to_base64(char asc)
{
    int base64_val = 0;
    if (is_upper(asc))
    {
        base64_val = asc - 'A';
    }
    else if (is_lower(asc))
    {
        base64_val = (asc - 'a') + 26;
    }
    else if (is_number(asc))
    {
        base64_val = (asc - '0') + 52;
    }
    else if (asc == '+')
    {
        base64_val = 62;
    }
    else if (asc == '/')
    {
        base64_val = 63;
    }
    return base64_val;
}

/**
 * base64码转换对应字符
 */
char base64_to(int val)
{
    char asc = 0;
    if (val >= 0 && val <= 25)
    {
        asc = 'A' + val;
    }
    else if (val >= 26 && val <= 51)
    {
        asc = (val + 'a') - 26;
    }
    else if (val >= 52 && val <= 61)
    {
        asc = (val + '0') - 52;
    }
    else if (val == 62)
    {
        asc = '+';
    }
    else if (val == 63)
    {
        asc = '/';
    }
    return asc;
}

/**
 * 从数组中获取最接近的值[实际算法基本上不会超过255,这里只使用unsigned char 类型]
 * app_val:与数组中对比的值
 * 返回与app_val最接近的数组元素结果
 */
unsigned char get_approach_val(unsigned char* buf, int buf_len, int app_val)
{
    int val = -1;
    int temp = 0, app = 0;
    for (int i = 0; i < buf_len; i++)
    {
        temp = abs(buf[i] - app_val);
        if (val == -1)
        {
            val = temp;
            app = buf[i];
        }
        else if (buf[i] == app_val)
        {
            app = buf[i];
            break;
        }
        else
        {
            if (temp < val)
            {
                val = temp;
                app = buf[i];
            }
        }
    }
    return app;
}

/**
 * 获取变量每一个位
 */
void get_bitval(const int var, int *bit_buf, int bit_len)
{
    int bit = bit_len - 1;
    for (int i = 0; i < bit_len; i++)
    {
        bit_buf[i] = var & (0x01 << bit) ? 1 : 0;
        bit--;
    }
}

/**
 * 相加,如果超过10,从0继续开始
 */
int num_add(int x, int y)
{
    int val = 0;
    val = x + y;
    if (val > 9)
    {
        val = 1 + ((x + y) % 10);
    }
    return val;
}

/**
 * 字符串十六进制转成数字
 */
int str_hex_anlyze(const char *__s)
{
    int i;
    int n = 0, t = 1;
    char *pt = NULL;
    if (__s[0] == '0' && __s[1] == 'x')
    {
        pt = (char *) &__s[2];
    }
    else
    {
        pt = (char *) __s;
    }
    for (i = 0; pt[i] != '\0'; i++)
    {
        if (is_upper(pt[i]) && pt[i] < 'G')
        {
            t = (pt[i] - 'A') + 10;
            if (i > 0)
            {
                n *= 16;
            }
            n += t;
        }
        else if (is_lower(pt[i]) && pt[i] < 'g')
        {
            t = (pt[i] - 'a') + 10;
            if (i > 0)
            {
                n *= 16;
            }
            n += t;
        }
        else if (is_number(pt[i]))
        {
            t = (pt[i] - '0');
            if (i > 0)
            {
                n *= 16;
            }
            n += t;
        }
    }
    return n;
}

/**
 * 字符排序
 * u:  0:升序  1.降序
 */
void sort(char *buf, int size, int u)
{
    int i, j;
    char temp = 0;
    for (i = 0; i < size; i++)
    {
        for (j = 0; j < size; j++)
        {
            if (u)
            {
                if (buf[i] > buf[j])
                {
                    temp = buf[i];
                    buf[i] = buf[j];
                    buf[j] = temp;
                }
            }
            else
            {
                if (buf[i] < buf[j])
                {
                    temp = buf[i];
                    buf[i] = buf[j];
                    buf[j] = temp;
                }
            }
        }
    }
}
/**
 *                                                  String Handle Function
 *   *******************************************************************************************************************|
 * */

/**
 * @brief 将字符串__s中包含在l_sig与r_sig中的子串提取在buf中
 * @param __s:字符串数据
 * @param buf: 字符串缓存数组
 * @param l_sig:左侧匹配字符串符号
 * @param r_sig:右侧匹配字符串符号
 * @param skip: 跳过匹配数据的次数，如果l_sig、r_sig分别为"("、")"，如果skip为2，那么第一对"()"的数据将被省略，继续匹配下一对"()"数据
 * @param empty: 指定空数据是否有效，如果l_sig、r_sig分别为"("、")"，empty为1，匹配到"()"数据，但是里面为空，那么次数据还是有效，否则将跳过空数据直到匹配到不为空的数据
 * @retval 返回最后字符串中__s中r_sig的地址,如果未匹配到子串，返回值为NULL
 */
char *str_get_internal_sub(const char *__s, char *buf, const char *l_sig, const char *r_sig, int skip, int empty)
{
    char *spt = NULL;
    int s_len = strlen(__s);
    int l_sig_len = strlen(l_sig);
    int r_sig_len = strlen(r_sig);
    int sig_index = -1;
    int i;
    if (skip == 0)
    {
        skip = 1;
    }
    while (skip--)
    {
        s_len = strlen(__s);
        sig_index = -1;
        if (strstr(__s, l_sig) != NULL && strstr(__s, r_sig) != NULL)
        { //judgament l_sig and r_sig is exsists
            if (strcmp(l_sig, r_sig) == 0)
            { //if left sign and right sign is same
                char *l_pt = NULL, *r_pt = NULL;
                for (i = 0; __s[i] != '\0';)
                {
                    if (sig_index == -1 && strncmp(&__s[i], l_sig, l_sig_len) == 0)
                    { //get left data index address
                        sig_index = 1;
                        l_pt = (char *) &__s[i];
                        i++;
                    }
                    else if (sig_index == 1 && strncmp(&__s[i], r_sig, r_sig_len) == 0)
                    {
                        r_pt = (char *) &__s[i];
                        if (((int) (r_pt - l_pt) == 1) && empty == 1)
                        { //if is empty data
                            l_pt = r_pt;
                            sig_index = -1;
                        }
                        else
                        { //have data, exit out
                            for (i = 0; i < (int) (r_pt - (l_pt + r_sig_len)); i++)
                            { //copy data
                                buf[i] = __s[l_pt - __s + l_sig_len + i];
                            }
                            spt = (char *) &__s[l_pt - __s + l_sig_len + i];
                            buf[i] = '\0';
                            break;
                        }
                    }
                    else
                    {
                        i++;
                    }
                }
            }
            else  // when the synbols on both sides are different//
            {
                int l_sig_index, r_sig_index;
                int max = 20; //max handle count
                while (max--)
                {
                    l_sig_index = 0;
                    r_sig_index = s_len;
                    /*-- -- -- --*/
                    for (i = 0; i < s_len; i++)
                    { //get left index
                        if (strncmp(&__s[i], l_sig, l_sig_len) == 0)
                        {
                            sig_index = i;
                        }
                        else if (sig_index != -1 && strncmp(&__s[i], r_sig, r_sig_len) == 0)
                        {
                            break;
                        }
                    }
                    l_sig_index = sig_index;
                    for (i = 0; i < s_len; i++)
                    { //get right index
                        if (strncmp(&__s[i], r_sig, r_sig_len) == 0 && i > l_sig_index)
                        {
                            r_sig_index = i;
                            spt = (char *) (&__s[i]); //point get
                            break;
                        }
                    }
                    for (i = 0; i < (int) (r_sig_index - l_sig_index - l_sig_len); i++)
                    {
                        buf[i] = __s[l_sig_index + l_sig_len + i];
                    }
                    spt = (char *) &__s[l_sig_index + l_sig_len + i];
                    buf[i] = '\0';
                    if ((strlen(buf) == 0) && empty == 1)
                    { //empty data
                        __s = spt + r_sig_len;
                        if (strncmp(__s, r_sig, r_sig_len) == 0)
                        { // if first sign is right sign
                            __s = __s + r_sig_len;
                            if (strstr(__s, r_sig) == NULL)
                            { // if r_sig is no exitst, return null
                                return NULL;
                            }
                        }
                        s_len = strlen(__s);
                        /* again... */
                    }
                    else
                    {
                        break;
                    }
                }
            }
        }
        else
        {
            return NULL;
        }
        __s = spt;
    }
    return spt; //return right sign address
}

/**
 * @brief 获取字符串中__s指定类型字符存放在buf中
 * @param __s:字符串数据
 * @param buf:提取数据存储的字符串缓存数组
 * @param upper:指定提取大写字符
 * @param lower:指定提取小写字符
 * @param num: 指定提取数字字符
 * @param sign: 指定提取特殊字符
 * @retval 返回buf处理后的结果指针
 */
char* str_get_chrs(const char *__s, char *buf, int upper, int lower, int num, int sign)
{
    int i;
    int count = 0;
    for (i = 0; __s[i] != '\0'; i++)
    {
        if ((is_upper(__s[i]) && upper != 0))
        {
            buf[count] = __s[i];
            count++;
        }
        else if (is_lower(__s[i]) && lower != 0)
        {
            buf[count] = __s[i];
            count++;
        }
        else if (is_number(__s[i]) && num != 0)
        {
            buf[count] = __s[i];
            count++;
        }
        else if (is_symbol(__s[i]) && sign != 0)
        {
            buf[count] = __s[i];
            count++;
        }
    }
    buf[count] = '\0';
    return buf;
}

/**
 * @brief 获取sub的数量
 * @param __s:字符串数据
 * @param sub: 需要匹配的子串
 * @retval 返回字符串__s中存在子串sub的数量
 */
int str_get_sub_num(const char *__s, const char *sub)
{
    int i;
    int count = 0;
    int sub_len = strlen(sub);
    for (i = 0; __s[i] != '\0';)
    {
        if (strncmp(&__s[i], sub, sub_len) == 0)
        {
            i += sub_len;
            count++;
        }
        else
        {
            i++;
        }
    }
    return count;
}

/**
 * @brief 获取chr的数量
 * @param __s:字符串数据
 * @param chr: 需要匹配的字符
 * @retval 返回字符串__s中存在字符chr的数量
 */
int str_get_chr_num(const char *__s, const char chr)
{
    int i;
    int count = 0;
    for (i = 0; __s[i] != '\0'; i++)
    {
        if (__s[i] == chr)
        {
            count++;
        }
    }
    return count;
}

/**
 * @brief 在字符串中删除指定子串
 * @param __s:字符串数据
 * @param sub: 需要删除的字符
 * @retval 返回处理后字符串__s地址
 */
char* str_del_sub(char *__s, const char *sub)
{
    int i, j = 0;
    int sub_len = strlen(sub);

    for (i = 0; __s[i] != '\0';)
    {
        if (strncmp(&__s[i], sub, sub_len) == 0)
        {
            i += sub_len;
        }
        else
        {
            __s[j] = __s[i];
            j++;
            i++;
        }
    }
    __s[j] = '\0';
    return __s;
}

/**
 * @brief 在字符串中插入子串
 *     注意：__s字符串数组要足够大，否则会造成数组越界修改到其他内存的值
 * @param __s:字符串数据
 * @param index:需要插入的位置
 * @param sub: 需要插入的子串
 * @retval 返回处理后字符串__s地址
 */
char* str_insert_sub(char *__s, int index, const char *sub)
{
    char temp[32];
    strcpy(temp, &__s[index]);
    strcpy(&__s[index], sub);
    strcat(__s, temp);
    return __s;
}

/**
 * @brief 字符串替换子串
 *     注意：__s字符串数组要足够大，否则会造成数组越界修改到其他内存的值
 * @param __s:字符串数据
 * @param olds:需要被替换的子串
 * @param news: 需要替换的新子串
 * @retval 返回处理后字符串__s地址
 */
char* str_replace_sub(char *__s, const char * olds, const char *news)
{
    char *pt = __s;
    int old_len = strlen(olds);
    int new_len = strlen(news);
    char temp[strlen(__s)];
    int i;
    while (*__s != '\0')
    {
        if (strncmp(__s, olds, old_len) == 0) //找到
        {
            strcpy(temp, &__s[old_len]); //保留后面数据
            for (i = 0; i < new_len; i++)
            {
                __s[i] = news[i];
            }
            __s[i] = '\0';
            strcat(__s, temp);
        }
        else
        {
            __s++;
        }
    }
    return pt;
}

/**
 * @brief 字符串替换字符
 *     注意：__s字符串数组要足够大，否则会造成数组越界修改到其他内存的值
 * @param __s:字符串数据
 * @param olds:需要被替换的字符
 * @param news: 需要替换的新字符
 * @retval 返回处理后字符串__s地址
 */
char* str_replace_chr(char *__s, const char olds, const char news)
{
    int i;
    for (i = 0; __s[i] != '\0'; i++)
    {
        if (__s[i] == olds)
        {
            __s[i] = news;
        }
    }
    __s[i] = '\0';
    return __s;
}

/**
 * @brief 删除字符串中指定类型的字符
 * @param __s:字符串数据
 * @param type: 需要删除的类型，该参数通过参数类型自动判断需要删除的类型，如果type为'0'，删除数字字符
 * @retval 返回处理后字符串__s地址
 */
char *str_del_type_chrs(char *__s, const char type)
{
    char *pt = __s;
    int i, j = 0;
    if (is_lower(type))
    {
        for (i = 0; __s[i] != '\0'; i++)
        {
            if (is_lower(__s[i]))
            {
                continue;
            }
            else
            {
                __s[j] = __s[i];
                j++;
            }
        }
    }
    else if (is_upper(type))
    {
        for (i = 0; __s[i] != '\0'; i++)
        {
            if (is_upper(__s[i]))
            {
                continue;
            }
            else
            {
                __s[j] = __s[i];
                j++;
            }
        }
    }
    else if (is_number(type))
    {
        for (i = 0; __s[i] != '\0'; i++)
        {
            if (is_number(__s[i]))
            {
                continue;
            }
            else
            {
                __s[j] = __s[i];
                j++;
            }
        }
    }
    else
    {
        for (i = 0; __s[i] != '\0'; i++)
        {
            if (!is_symbol(__s[i]))
            {
                __s[j] = __s[i];
                j++;
            }
            else
            {
                continue;
            }
        }
    }
    __s[j] = '\0';
    return pt;
}

/**
 * @brief 获取字符串中最大的字符
 * @param __s:字符串数据
 * @param upper: 指定查找大写字母
 * @param lower: 指定查找小写字母
 * @param num: 指定查找字符数字
 * @param sign: 指定查找特殊字符
 * @retval 返回最大字符
 */
char str_get_max_chr(const char *__s, int upper, int lower, int num, int sign)
{
    int i;
    char chr = 0;
    for (i = 0; __s[i] != '\0'; i++)
    {
        if (upper == 1 && is_upper(__s[i]) && __s[i] > chr)
        {
            chr = __s[i];
        }
        else if (lower == 1 && is_lower(__s[i]) && __s[i] > chr)
        {
            chr = __s[i];
        }
        else if (num == 1 && is_number(__s[i]) && __s[i] > chr)
        {
            chr = __s[i];
        }
        else if (sign == 1 && is_symbol(__s[i]) && __s[i] > chr)
        {
            chr = __s[i];
        }
    }
    return chr;
}

/**
 * @brief 获取字符串中最小的字符
 * @param __s:字符串数据
 * @param upper: 指定查找大写字母
 * @param lower: 指定查找小写字母
 * @param num: 指定查找字符数字
 * @param sign: 指定查找特殊字符
 * @retval 返回最小字符
 */
char str_get_min_chr(const char *__s, int upper, int lower, int num, int sign)
{
    int i;
    char chr = 127;
    for (i = 0; __s[i] != '\0'; i++)
    {
        if (upper == 1 && is_upper(__s[i]) && __s[i] < chr)
        {
            chr = __s[i];
        }
        else if (lower == 1 && is_lower(__s[i]) && __s[i] < chr)
        {
            chr = __s[i];
        }
        else if (num == 1 && is_number(__s[i]) && __s[i] < chr)
        {
            chr = __s[i];
        }
        else if (sign == 1 && is_symbol(__s[i]) && __s[i] < chr)
        {
            chr = __s[i];
        }
    }
    return chr;
}

/**
 * @brief 获取字符串__s中指定类型的字符数量
 * @param __s:字符串数据
 * @param type: 需要计数字符的类型，该参数通过参数类型自动判断需要计数的类型，如果type为'0'，计数数字字符
 * @retval 返回字符数量
 */
int str_get_type_num(const char *__s, const char type)
{
    int i;
    int count = 0;
    for (i = 0; __s[i] != '\0'; i++)
    {
        if (is_upper(type) && is_upper(__s[i]))
        {
            count++;
        }
        else if (is_lower(type) && is_lower(__s[i]))
        {
            count++;
        }
        else if (is_number(type) && is_number(__s[i]))
        {
            count++;
        }
        else if (is_symbol(type) && is_symbol(__s[i]))
        {
            count++;
        }
    }
    return count;
}

/**
 * @brief 字符串__s查找指定字符
 * @param __s:字符串数据
 * @param chr: 需要查找的字符
 * @retval 返回查找到字符的__s地址，查不到返回NULL
 */
char* str_find_chr(const char *__s, const char chr)
{
    int i;
    for (i = 0; __s[i] != '\0'; i++)
    {
        if (__s[i] == chr)
        {
            return (char *) (&__s[i]);
        }
    }
    return NULL;
}

/**
 * @brief 计算字符串__s字符类型的个数
 * @param __s:字符串数据
 * @param upper: 存放大写字母数量的指针变量
 * @param lower: 存放小写字母数量的指针变量
 * @param num: 存放字符数字数量的指针变量
 * @param sign: 存放特殊字符数量的指针变量
 * @retval None
 */
void str_get_count_type(const char *__s, int *upper, int *lower, int *num, int *sign)
{
    int i, j = 0;
    char temp[strlen(__s)];
    temp[0] = '\0';
    *upper = 0;
    *lower = 0;
    *num = 0;
    *sign = 0;

    for (i = 0; __s[i] != '\0'; i++)
    {
        if (is_upper(__s[i]))
        {
            if (str_find_chr(temp, __s[i]) == NULL)
            {
                temp[j] = __s[i];
                temp[j + 1] = '\0';
                (*upper)++;
                j++;
            }
        }
        else if (is_lower(__s[i]))
        {
            if (str_find_chr(temp, __s[i]) == NULL)
            {
                temp[j] = __s[i];
                temp[j + 1] = '\0';
                (*lower)++;
                j++;
            }
        }
        else if (is_number(__s[i]))
        {
            if (str_find_chr(temp, __s[i]) == NULL)
            {
                temp[j] = __s[i];
                temp[j + 1] = '\0';
                (*num)++;
                j++;
            }
        }
        else if (is_symbol(__s[i]))
        {
            if (str_find_chr(temp, __s[i]) == NULL)
            {
                temp[j] = __s[i];
                temp[j + 1] = '\0';
                (*sign)++;
                j++;
            }
        }
    }
}

/**
 * @brief 字符串__s去除重复字符
 * @param __s:字符串数据
 * @retval 返回处理后的结果
 */
char *str_set(char *__s)
{
    int i, j = 0;
    int len = strlen(__s);
    char temp[len + 1];
    memset((char *) temp, 0, len);
    temp[len] = '\0';
    for (i = 0; __s[i] != '\0'; i++)
    {
        if (strchr(temp, __s[i]) == NULL)
        {
            temp[j] = __s[i];
            j++;
        }
    }
    temp[j] = '\0';
    strcpy(__s, temp);
    return __s;
}

/**
 * @brief 寻找字符串__s中l_sig和r_sig外围的字符chr是否存在
 *     例: str_find_peripheral_chr(str,"<",">",'A')
 * @param __s:字符串数据
 * @param l_sig:字符串符号
 * @param r_sig:字符串符号
 * @param chr:需要查找的字符
 * @retval 如果找到返回1
 */
int str_find_peripheral_chr(const char *__s, const char *l_sig, const char *r_sig, const char chr)
{
    char buf[32];
    char *spt = str_get_internal_sub(__s, buf, l_sig, r_sig, 1, 0);
    if (spt == NULL)
    {
        return -1;
    }
    else
    {
        char temp[32] = "";
        strcpy(temp, __s);
        str_del_sub(temp, buf);
        if (str_find_chr(temp, chr) != NULL)
        {
            return 1;
        }
        else
        {
            return 0;
        }
    }
}

int rfid_card_handle_task4(char *infoA, char *infoB)
{ //返回r值
    int r = 0;
    char temp[15];
    char infoA_number[4];
    char infoB_formula[15];
    //get "[", "]" inside data
    char *s = str_get_internal_sub(infoA, temp, "[", "]", 1, 0);
    if (str_get_type_num(temp, '0') != 3) //如果里面数字数量不为3，获取下一个[]数据
    { //防止干扰误判数据
        s = str_get_internal_sub(s, temp, "[", "]", 1, 0);
    }
    int j = 0;
    for (int i = 0; i < strlen(temp); i++)
    {
        if (is_number(temp[i]))
        {
            infoA_number[j] = temp[i];
            j++;
        }
    }
    infoA_number[j] = '\0';
    if (infoA_number[0] == infoA_number[1] || infoA_number[0] == infoA_number[2] || infoA_number[1] == infoA_number[2])
    { //如果存在重复数字,重新获取
        s = str_get_internal_sub(s, temp, "[", "]", 1, 0);
        for (int i = 0, j = 0; i < strlen(temp); i++)
        {
            if (is_number(temp[i]))
            {
                infoA_number[j] = temp[i];
                j++;
            }
        }
    }
    //info A over
    printf("info A '[]' inside data is:%s, infoA_number is:%s\r\n", temp, infoA_number);
    //start handle info B data
    s = str_get_internal_sub(infoB, infoB_formula, "{", "}", 1, 0);
    int flag = 0;  //标志符号
    for (int i = 0; i < strlen(infoB_formula); i++)
    {
        if (is_symbol(infoB_formula[i]))
        { // if is symbol char
            if ((infoB_formula[i] == '+' || infoB_formula[i] == '-' || infoB_formula[i] == '*'
                    || infoB_formula[i] == '/' || infoB_formula[i] == '^') == 0)
            { // if chr not is '+','-','*','/','^'.
                flag = 1;
            }
        }
    }
    if (flag == 1)
    { //如果该数据参与其他特殊符号，重新获取下一个"{}"数据
        s = str_get_internal_sub(s, infoB_formula, "{", "}", 1, 0);
    }
    printf("infoB_formula is:%s\r\n", infoB_formula);
    //ok next handle...
    sort(infoA_number, strlen(infoA_number), 0); //排序，升序
    str_replace_chr(infoB_formula, 'a', infoA_number[0]); //替换a
    str_replace_chr(infoB_formula, 'b', infoA_number[1]); //替换b
    str_replace_chr(infoB_formula, 'c', infoA_number[2]); //替换c
    printf("infoB_formula data is:%s\r\n", infoB_formula);
    //get r value
    r = (int) str_operator(infoB_formula);
    return r;
}

//void rfid_card_handle_task11(char *card1, char *card2_1, char *card2_2, int *x, int *z)
//{
//  int i, j, tick = 0;
//  unsigned char card2_cmd[7] = {0};
//  //get rfid card 2' A command
//  for (i = 0, j = 0; i < 12; i++)
//  {
//    if (is_hex(card1[i]) && tick == 0)
//    {
//      card2_cmd[j] = to_number(card1[i])*16;
//      tick = 1;
//    }
//    else if (is_hex(card1[i]) && tick == 1)
//    {
//      card2_cmd[j] += to_number(card1[i]);
//      j++;
//      tick = 0;
//    }
//  }
//  printf("card2_cmd:%#x %#x %#x %#x %#x %#x\n",card2_cmd[0],card2_cmd[1],card2_cmd[2],card2_cmd[3],card2_cmd[4],card2_cmd[5]);
//  /**
//   *                handle card 2 ...
//   *
//   * */
//
//
//  /**
//   *                end ...
//   * */
//  //get x, z value
//  j = tick = 0;
//  for (i = 0; i < 6; i++)
//  {
//    if (is_hex(card2_1[i]) && j == 0)
//    {
//      *z = to_number(card2_1[i])*16;
//      j = 1;
//    }
//    else if (is_hex(card2_1[i]) && j == 1)
//    {
//      *z += to_number(card2_1[i]);
//    }
//    if (is_hex(card2_2[i]) && tick == 0)
//    {
//      *x = to_number(card2_2[i])*16;
//      tick = 1;
//    }
//    else if (is_hex(card2_2[i]) && tick == 1)
//    {
//      *x += to_number(card2_2[i]);
//    }
//  }
//  printf("x:%#x z:%#x\r\n",*x,*z);
//}

void rfid_card_handle_task11_get_key(char *card1, uint8_t *key)
{
    int i, j, tick = 0;
    //get rfid card 2' A command
    for (i = 0, j = 0; i < 12; i++)
    {
        if (is_hex(card1[i]) && tick == 0)
        {
            key[j] = to_number(card1[i]) * 16;
            tick = 1;
        }
        else if (is_hex(card1[i]) && tick == 1)
        {
            key[j] += to_number(card1[i]);
            j++;
            tick = 0;
        }
    }

}

const unsigned char ITA2[36][7] = { { '1', '1', '0', '0', '0', '0', '1' }, { '1', '0', '0', '0', '1', '1', '0' }, { '1',
        '0', '1', '0', '1', '0', '0' }, { '1', '0', '0', '0', '0', '1', '0' }, { '1', '0', '0', '0', '0', '0', '0' }, {
        '1', '0', '1', '0', '0', '1', '0' }, { '1', '0', '0', '0', '0', '0', '1' },
        { '1', '0', '1', '0', '0', '0', '0' }, { '1', '1', '0', '0', '0', '1', '1' }, { '1', '0', '1', '1', '0', '0',
                '0' }, { '1', '0', '0', '1', '0', '0', '0' }, { '1', '1', '0', '1', '0', '0', '0' }, { '1', '0', '0',
                '1', '1', '1', '0' }, { '1', '0', '0', '1', '1', '0', '1' }, { '1', '1', '0', '0', '0', '1', '0' }, {
                '1', '0', '1', '1', '0', '1', '0' }, { '1', '0', '0', '1', '0', '1', '0' }, { '1', '1', '0', '0', '0',
                '0', '0' }, { '1', '1', '0', '1', '1', '1', '0' }, { '1', '0', '1', '1', '0', '1', '1' }, { '1', '1',
                '0', '1', '0', '1', '0' }, { '1', '0', '0', '1', '1', '0', '0' }, { '1', '0', '1', '1', '1', '0', '1' },
        { '1', '1', '0', '0', '1', '0', '0' }, { '1', '1', '1', '1', '1', '1', '1' }, { '1', '1', '0', '1', '1', '1',
                '1' }, { '1', '1', '0', '1', '1', '0', '1' }, { '1', '0', '1', '1', '1', '0', '0' }, { '1', '1', '1',
                '0', '1', '1', '1' }, { '1', '1', '1', '0', '0', '1', '1' }, { '1', '1', '1', '0', '0', '0', '1' }, {
                '1', '0', '1', '1', '0', '0', '1' }, { '1', '1', '0', '0', '1', '0', '1' }, { '1', '1', '1', '1', '0',
                '1', '0' }, { '1', '1', '0', '1', '0', '0', '1' }, { '1', '1', '0', '1', '1', '0', '0' } };
const unsigned char ITA1[36] = { 'A', 'B', 'C', 'D', 'E', 'F', 'H', 'I', 'J', 'K', 'L', 'M', 'O', 'P', 'Q', 'R', 'S',
        'T', 'V', 'W', 'X', 'Y', 'Z', 'G', '0', '1', '2', 'N', '3', '4', '5', 'U', '6', '7', '8', '9' };

char decodeITA2(const char *input)
{
    for (int i = 0; i < 36; i++)
    {
        if (memcmp(input, ITA2[i], 7) == 0)
        {
            return ITA1[i];
        }
    }
    // Return '@' if no match found
    return '@';
}

/**
 *
 *
 *
 * */

//cmd:无线充电开启码数组
void task2_handle(char *qrr, char *qrg, char *qrb, char *qry, unsigned char *cmd)
{
    int M = 0;
    char qr_r_num[16];
    char qr_g_num[16];
    char qr_b_num[16];
    char qr_y_num[16];
    //get this number type
    str_get_chrs(qrr, qr_r_num, 0, 0, 1, 0);
    str_get_chrs(qrg, qr_g_num, 0, 0, 1, 0);
    str_get_chrs(qrb, qr_b_num, 0, 0, 1, 0);
    str_get_chrs(qry, qr_y_num, 0, 0, 1, 0);

    M = to_number(qr_r_num[0]);  //get red qrcode number type data for M
    rt_kprintf("M:%dr\n", M);
    //排序,升序
    sort(qr_g_num, strlen(qr_g_num), 0);
    sort(qr_b_num, strlen(qr_b_num), 0);
    sort(qr_y_num, strlen(qr_y_num), 0);

    int errg = 0, errb = 0, erry = 0;  //公差
    //获取公差
    for (int i = 0; i < strlen(qr_g_num); i++)
    {
        if (i > 0)
        {
            errg += to_number(qr_g_num[i]) - to_number(qr_g_num[i - 1]);
        }
    }
    errg /= (strlen(qr_g_num) - 1);
    for (int i = 0; i < strlen(qr_b_num); i++)
    {
        if (i > 0)
        {
            errb += to_number(qr_b_num[i]) - to_number(qr_b_num[i - 1]);
        }
    }
    errb /= (strlen(qr_b_num) - 1);
    for (int i = 0; i < strlen(qr_y_num); i++)
    {
        if (i > 0)
        {
            erry += to_number(qr_y_num[i]) - to_number(qr_y_num[i - 1]);
        }
    }
    erry /= (strlen(qr_y_num) - 1);
    // ---------------------------------------//
    if (errg == M)
    {
        cmd[0] = M * 16;
        cmd[0] += to_number(qr_g_num[0]);
        cmd[1] = M * 16;
        cmd[1] += to_number(qr_g_num[1]);
        cmd[2] = M * 16;
        cmd[2] += to_number(qr_g_num[2]);
    }
    else if (errb == M)
    {
        cmd[0] = M * 16;
        cmd[0] += to_number(qr_b_num[0]);
        cmd[1] = M * 16;
        cmd[1] += to_number(qr_b_num[1]);
        cmd[2] = M * 16;
        cmd[2] += to_number(qr_b_num[2]);
    }
    else if (erry == M)
    {
        cmd[0] = M * 16;
        cmd[0] += to_number(qr_y_num[0]);
        cmd[1] = M * 16;
        cmd[1] += to_number(qr_y_num[1]);
        cmd[2] = M * 16;
        cmd[2] += to_number(qr_y_num[2]);
    }
    rt_kprintf("无线电开启码: %#x %#x %#x\n", cmd[0], cmd[1], cmd[2]);
}

/**
 * 字符循环左移
 */
int left_move(int chr, int move)
{
    return (chr >> (8 - move) | (chr << move));
}

/**
 * 字符循环右移
 */
int right_move(int chr, int move)
{
    return (chr << (8 - move) | (chr >> move));
}





////////////////////////////////////////////////////////////7.24第4题//////////////////////////////////
//提取指定括号[]里面的数据
void square_data( char *input, char *output) {
    const char *start = NULL;
    const char *end = NULL;
    int depth = 0;
    int max_depth = 0;
    const char *max_start = NULL;
    const char *max_end = NULL;

    for (const char *ptr = input; *ptr != '\0'; ++ptr) {
        if (*ptr == '[') {
            depth++;
            if (depth > max_depth) {
                max_depth = depth;
                start = ptr + 1;
            }
        } else if (*ptr == ']') {
            if (depth == max_depth) {
                end = ptr;
                max_start = start;
                max_end = end;
            }
            depth--;
        }
    }

    if (max_start && max_end && max_start < max_end) {
        size_t length = max_end - max_start;
        strncpy(output, max_start, length);
        output[length] = '\0'; // 用空字符结束输出字符串
    } else {
        output[0] = '\0'; // 如果没有找到有效括号返回空
    }
}


int Get_Number_int(char*p, char*relust)
{
    int count = 0;
    char len = strlen(p);

    for (int i = 0; i < len; i++)
    {
        if (p[i] >= '0' && p[i] <= '9')
        {
            relust[count++] = p[i]-'0';
        }
    }
    relust[count] = '\0'; //结尾加上字符串结束符
    return count;
}
//提取指定括号{}里面的数据

void brace_data( char *input, char *output) {
    const char *start = NULL;
    const char *end = NULL;
    int depth = 0;
    int max_depth = 0;
    const char *max_start = NULL;
    const char *max_end = NULL;

    for (const char *ptr = input; *ptr != '\0'; ++ptr) {
        if (*ptr == '{') {
            depth++;
            if (depth > max_depth) {
                max_depth = depth;
                start = ptr + 1;
            }
        } else if (*ptr == '}') {
            if (depth == max_depth) {
                end = ptr;
                max_start = start;
                max_end = end;
            }
            depth--;
        }
    }

    if (max_start && max_end && max_start < max_end)
    {
        size_t length = max_end - max_start;
        strncpy(output, max_start, length);
        output[length] = '\0'; // 用空字符结束输出字符串
    }
    else
    {
        output[0] = '\0'; // 如果没有找到有效括号返回空
    }
}

void LFSR(char *Y,char *D,int *out){

    char brace_data_y_out [50] = {0},brace_data_D_out [50] = {0},Y_INT [50] = {0},D_INT [50] = {0},Fout[50]={0},data[50] = {0};

    brace_data(Y,brace_data_y_out);
    brace_data(D,brace_data_D_out);

    Get_Number_int(brace_data_y_out,Y_INT);
    int len = Get_Number_int(brace_data_D_out,D_INT),outlen=0;

    for(int i = 0;i< 48;i++)
    {
        for(int j=len-1;j>=0;j--)
            data[j]=Y_INT[j]*D_INT[j];
        for(int j=len-1;j>0;j--){
            data[j-1]=data[j]^data[j-1];
        }
        Fout[outlen++] = Y_INT[len-1];
        for(int j = len-1;j>0;j--)
            Y_INT[j]=Y_INT[j-1];
        Y_INT[0] = data[0];

    }
    for(int i =0;i<6;i++){
        out[i] = (Fout[i*8+0]<<7|Fout[i*8+1]<<6|Fout[i*8+2]<<5|Fout[i*8+3]<<4|Fout[i*8+4]<<3|Fout[i*8+5]<<2|Fout[i*8+6]<<1|Fout[i*8+7])&0x00ff;
        printf("\n%#x ",out[i]);
        printf("%d ",out[i]);
    }
}

////////////****************** 7.25 第三模块 任务二*********************///////////////////

// 将十进制数转换为对应的 ASCII 码
char to_ascii(int dec) {
    if (dec >= 0 && dec <= 9) {
        return '0' + dec;
    } else {
        return -1;  // 非法输入
    }
}




///////////////////////////////////////8.13第二模块////////////////////////////////////


//将字母与数字往后移两位
//将字母跟数字都往后移两位，若数字超过9，则从0继续开始位移，若字母超过Z则从A继续开始位移。
void shiftString(char *str) {
    while (*str) {
        if (isdigit(*str)) {
            // 数字字符处理
            *str = (*str - '0' + 2) % 10 + '0';
        } else if (isalpha(*str)) {
            // 字母字符处理
            if (*str >= 'A' && *str <= 'Z') {
                *str = (*str - 'A' + 2) % 26 + 'A';
            } else if (*str >= 'a' && *str <= 'z') {
                *str = (*str - 'a' + 2) % 26 + 'a';
            }
        }
        str++;
    }
}



void RFID1_second( char *str,char *output)
{
    int i,count = 0;

    int len = strlen(str);

    for (i = 0; i < len; i++)
    {
        if( (isdigit(str[i]) != 0) || (isalpha(str[i]) != 0))
        {
            output[count] = str[i];
            count++;
        }
    }

    output[count] = '\0';

    rt_kprintf("RFID1提取出来的数据： %s\n",output);

    shiftString(output);

    rt_kprintf("RFID1位移之后的数据： %s\n",output);

}


void jingtai7_second(char *str, char *output)
{
    rt_kprintf("静态标志物A数据： %s\n",str);
    Get_Number(str,output);

    rt_kprintf("静态标志物A提取出来的数字： %s\n",output);


}

void RFID2_second( char *str,char *output)
{
    int count = 0,temp = 0;

    rt_kprintf("RFID2原始数据： %s\n",str);

    for(int i = 0; i < 16; i++)
    {
        if(str[i] != '0')
        {
            temp = i;
            for(int j = 0; j < 6; j++,temp++)
            {
                if( (isdigit(str[temp]) != 0) || (isalpha(str[temp]) != 0))
                {
                    output[count] =   str[temp];
                }
                else
                {
                    output[count] =   '*';
                }
                count++;
            }
            output[count] = '\0';
            rt_kprintf("RFID2提取出残缺车牌： %s\n",output);
            return;
        }
    }
}

char renwu12_second(char * _s, char * str)
{
    int count = 0;
    for(int i = 0; i < 6; i++)
    {
        if(_s[i] != '*')
        {
            if(_s[i] == str[i])
            {
                count++;
            }
        }
    }
    if(count == 3)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

int RW2_RFID(char *rfid1, char *rfid2, char *rfid3) {
    if (rfid1 == NULL || rfid2 == NULL || rfid3 == NULL)
        return 0;
    char str = 0;
    char *rfid_array[] = {rfid1, rfid2, rfid3};
    char return_data[50] = {'\0'};
    int indexes = 0, ESC = 0, sign;

    for (int k = 0; k < 3; k++) {
        char *rfid = rfid_array[k];
        sign = 0;
        for (int i = 0; i < 16 && rfid[i] != '\0'; i++) {
            if (isalpha(rfid[i])) {  // 字母
                str = rfid[i];
            } else if (isdigit(rfid[i])) {  // 数字
                return_data[indexes++] = rfid[i];
                sign = 1;
            }
        }
        if (sign)
            return_data[indexes++] = '+';
    }

    if (indexes > 0) {
        return_data[indexes - 1] = '\0';  // 移除最后一个多余的 '+'
        ESC = (int) evaluateExpression(return_data);
        printf("%c>>%d\n", str, ESC);
        if (str >= 'A' && str <= 'Z') {
            ESC = (str - 'A' + ESC) % 26 + 'A';
        } else if (str >= 'a' && str <= 'z') {
            ESC = (str - 'a' + ESC) % 26 + 'a';
        }
    } else {
        return str;
    }
    return ESC;
}

typedef struct
{
    char saddle;
    char x;
    char y;
} saddle_t;


void qr_get_data(char *qr_data, unsigned char cmd[])
{

  char sheel[4][4] = {0};

  //获取数据长度
  int len = strlen(qr_data);

  //填表
  int index = 0;
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      if (index < len)
      {
        sheel[i][j] = qr_data[index];
        index++;
      }
      else
      {
        sheel[i][j] = index-len+1;
        index++;
      }
    }
  }
  //打印，记录最大最小
  char max, min;
  index = 0;
  saddle_t saddle_sheel[2][4] = {0};
  for (int i = 0; i < 4; i++)
  {
    max = 0;
    min = 127;
    for (int j = 0; j < 4; j++)
    {
      if (max < sheel[j][i])
      {
        max = sheel[j][i];
        saddle_sheel[0][index].x = i;
        saddle_sheel[0][index].y = j;
        saddle_sheel[0][index].saddle = max;
      }
    }
    for (int j = 0; j < 4; j++)
    {
      if (min > sheel[i][j])
      {
        min = sheel[i][j];
        saddle_sheel[0][index].x = j;
        saddle_sheel[1][index].y = i;
        saddle_sheel[1][index].saddle = min;
      }
    }
    index++;

  }

  //获取鞍点
  saddle_t saddle_point = {0};
//  for (int i = 0; i < 4; i++)
//  {
//    rt_kprintf("[max:%d,%d,%d] ",saddle_sheel[0][i].saddle,saddle_sheel[0][i].x,saddle_sheel[0][i].y);
//  }
//  print("\n");
//  for (int i = 0; i < 4; i++)
//  {
//    rt_kprintf("[min:%d,%d,%d] ",saddle_sheel[1][i].saddle,saddle_sheel[1][i].x,saddle_sheel[1][i].y);
//  }
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 4; j++)
    {
      if (saddle_sheel[0][i].saddle == saddle_sheel[1][j].saddle)
      {
        saddle_point = saddle_sheel[0][i];
      }
    }
  }

  cmd[0] = saddle_point.saddle; //鞍点作为开启码第一个字节
  cmd[1] = saddle_point.x*16+saddle_point.y; //鞍点行列位置作为开启码第二个字节
  //第二步，循环左移四位
  unsigned char temp1, temp2;
  unsigned int move_line[4] = {0};
  for (int i = 0; i < 4; i++)
  {
    move_line[i] = (sheel[0][i]<<24) | (sheel[1][i]<<16) | (sheel[2][i]<<8) | sheel[3][i];
    //循环左移4位
    move_line[i] = ((move_line[i] >> (32-4)) | (move_line[i] << 4));

  }

  //获取剩余开启码
  unsigned char Tdata[8] = {0};
  Tdata[0] = (move_line[0]>>24)|(move_line[1]>>24);
  Tdata[1] = ((move_line[0]>>16)&0xFF)|((move_line[1]>>16)&0xFF);
  Tdata[2] = ((move_line[0]>>8)&0xFF)|((move_line[1]>>8)&0xFF);
  Tdata[3] = (move_line[0]&0xFF)|(move_line[1]&0xFF);
  Tdata[4] = (move_line[2]>>24)|(move_line[3]>>24);
  Tdata[5] = ((move_line[2]>>16)&0xFF)|((move_line[3]>>16)&0xFF);
  Tdata[6] = ((move_line[2]>>8)&0xFF)|((move_line[3]>>8)&0xFF);
  Tdata[7] = (move_line[2]&0xFF)|(move_line[3]&0xFF);


  cmd[2] = (Tdata[0] + Tdata[1])&0xff;
  cmd[3] = (Tdata[2] - Tdata[3])&0xff;
  cmd[4] = (Tdata[4] & Tdata[5])&0xff;
  cmd[5] = (Tdata[6] ^ Tdata[7])&0xff;

}
