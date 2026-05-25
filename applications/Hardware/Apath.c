#include "Apath.h"
#include <rtthread.h>
LinkList InitList()
{
    LinkList L = (LinkList)rt_malloc(sizeof(LNode));
    if (L == NULL)
    {
        rt_kprintf("Defeat!");
        exit(1);
     }
     memset(L, 0, sizeof(LNode));

     return L;
 }//LinkList()

 LNode** malloc_array2D(int row, int col)
 {
     LNode** map = (LNode**)rt_malloc(row * sizeof(LNode*) + row * col * sizeof(LNode));
     LNode* head = (LNode*)(map + row);
     for (int i = 0; i < row; ++i)
         map[i] = head + i * col;
     return map;
 }

 LNode** Translate_array(int array[][MAP_MAX_Y], int row, int col)
 {
     LNode **map = malloc_array2D(row, col);
     for (int i = 0; i < row; ++i)
         for (int j = 0; j < col; ++j)
         {
             (map[i] + j)->data = array[i][j];
             (map[i] + j)->G = 0;
             (map[i] + j)->H = 0;
             (map[i] + j)->F = 0; //(map[i] + j)->G + (map[i] + j)->H;
             (map[i] + j)->x = i;
             (map[i] + j)->y = j;
             (map[i] + j)->Close_flag = 0;
             (map[i] + j)->OPen_flag = 0;
             (map[i] + j)->next = NULL;
             (map[i] + j)->path_next = NULL;
         }
     return map;
 }

 void free_array2D(LNode **arr)
 {
     rt_free(arr);
 }
void free_List(LinkList arr)
{
    rt_free(arr);
}
 //二维数组的访问必须指明位数，否则编译器不能解析
 void output(LNode** array, int row, int col)
 {

     for (int i = 0; i < row; ++i)
     {
         for (int j = 0; j < col; ++j)
         {
             rt_kprintf("%d\t", (array[i] + j)->data);
         }
         rt_kprintf("\n");
     }

     for (int i = 0; i < row; ++i)
     {
         for (int j = 0; j < col; ++j)
         {
             rt_kprintf("(%d,%d),%d\t", i, j, (array[i] + j)->data);
         }
         rt_kprintf("\n");
     }
 }

 //从数组中找到始点
 LNode* find_start_LNode(LNode** Arr, int row, int col)
 {
     LNode* start_LNode = NULL;
     for (int i = 0; i < row; ++i)
     {
         for (int j = 0; j < col; ++j)
         {
             if (2 == (Arr[i] + j)->data)
             {
                 start_LNode = (Arr[i] + j);
                 //起点H=0,G=0,F=0
                 start_LNode->G = 0;
                 start_LNode->H = 0;
                 start_LNode->F = 0; //起点，则默认所有值为0
                 return start_LNode; //返回节点
             }
         }
     }
     return NULL;
 }

 //从数组中找到终点
 LNode* find_end_LNode(LNode** Arr, int row, int col)
 {
     LNode* end_LNode = NULL;
     for (int i = 0; i < row; ++i)
     {
         for (int j = 0; j < col; ++j)
         {
             if (3 == (Arr[i] + j)->data)
             {
                 end_LNode = (*(Arr + i) + j);
                 end_LNode->F = 0;
                 end_LNode->G = 0;
                 end_LNode->H = 0;
                 return end_LNode; //返回节点
             }
         }
     }
     return NULL;
 }

 //计算节点的G值 ，上下左右移动+10，四个角落移动+14
 int count_LNode_G(LNode* curLNode, LNode* aheadLNode)
 {
     if (curLNode->x == aheadLNode->x && curLNode->y == aheadLNode->y)
         return 0;

     if (aheadLNode->x - curLNode->x != 0 && aheadLNode->y - curLNode->y != 0)
         curLNode->G = aheadLNode->G + 14;
     else
         curLNode->G = aheadLNode->G + 10;
     return curLNode->G;
 }

 //计算节点的H值
 int count_LNode_H(LNode* curLNode, LNode* endLNode)
 {
     curLNode->H = abs(endLNode->x - curLNode->x) * 10 + abs(endLNode->y - curLNode->y) * 10;    //由于取了绝对值，endLNode->x - curLNode->x和curLNode->x - endLNode->x没什么区别
     return curLNode->H;
 }

 //计算节点的F值
 int count_LNode_F(LNode* curLNode)
 {
     curLNode->F = curLNode->G + curLNode->H;
     return curLNode->F;
 }

 //按从小到大的顺序
 void push_OpenList_Node(LinkList L, LNode *elem)
 {
     LNode *p, *q;
     p = q = L;
     while (p->next != NULL && p->F < elem->F)
     {
         q = p;
         p = p->next;
     }

     if (p->F < elem->F)
         q = p;

     elem->next = q->next;
     q->next = elem;
     //插入成功，更改属性值OPen_flag = 1
     elem->OPen_flag = 1;
 }

 //返回开放列表中F值最小的节点
 LNode* pop_OpenList_minNode(LinkList L_OpenList)
 {
     LNode *elem = NULL;
     if (L_OpenList->next) //为了安全，防止访问空指针
     {
         L_OpenList->next->OPen_flag = 0;
         elem = L_OpenList->next;
         L_OpenList->next = L_OpenList->next->next;
         elem->next = NULL;
     }
     else
         rt_kprintf("have a NULL point in pop_OpenList_mimNode()");
     return elem;
 }

 //插入OpenList中F值最小的节点到CloseList中去
 bool insert_Into_CloseList(LNode* min_Open, LinkList L_CloseList)
 {
     //对于CloseList中的节点并不需要排序,采用头插法
     min_Open->next = L_CloseList->next;
     L_CloseList->next = min_Open;
     min_Open->Close_flag = 1;
     return TURE;
 }


 bool isExist_openList(LNode* curLNode)
 {
     return curLNode->OPen_flag;
 }

 bool isExist_closeList(LNode* curLNode)
 {
     return curLNode->Close_flag;
 }

 bool isobstacle(LNode* curLNode)
 {
     if (curLNode->data == 1)
         return TURE;
     else
         return FAULT;
 }

 //该节点是否可以加入开放列表
 bool CanJoinOpenList(LNode* cur)
 {
     if (cur->x > -1 && cur->y > -1) //边界检测
     {
         if (!isExist_closeList(cur) && !isobstacle(cur)) //既不在关闭列表里，也不是障碍物
         {
             return TURE;
         }
         else
             return FAULT;
     }
     return FAULT;
 }

 void insert_open(LNode *Node, LNode* ahead, LNode* endLNode, LinkList open_list, LNode** Arr)
 {
     if (!CanJoinOpenList(Node))
         return;

     if (isExist_openList(Node))          //在开放链表里面
     {
         //经由ahead节点，会不会使得F的值更小
         if (Node->x - ahead->x != 0 && Node->y - ahead->y != 0)       //Node在四个角落
         {
             if (Node->F > (ahead->F + 14))                      //加大F和G值
             {
                 count_LNode_G(Node, ahead);
                 count_LNode_F(Node); //H值没有改变，所以还是原来的值
                 Node->path_next = ahead; //也不用再插入
             }
         }
         else                                                       //Node不在四个角落
         {
             if (Node->F > (ahead->F + 10))                      //加大F和G值
             {
                 count_LNode_G(Node, ahead);
                 count_LNode_F(Node); //H值没有改变，所以还是原来的值
                 Node->path_next = ahead; //也不用再插入
             }
         }
     }
     else //不在开放链表里面
     {
         count_LNode_G(Node, ahead);
         count_LNode_H(Node, endLNode);
         count_LNode_F(Node);
         Node->path_next = ahead;
         push_OpenList_Node(open_list, Node);
     }
 }

 void check_around_curNode(LNode* cur, LNode* endLNode, LinkList open_list, LNode** Arr)
 {
     const int x = cur->x;
     const int y = cur->y;

     //检查边界，画图标记下已经检查的节点
     if (y + 1 < MAP_MAX_Y)
     {
         insert_open(Arr[x] + y + 1, cur, endLNode, open_list, Arr);

//         if (x + 1 < MAP_MAX_X)
//             insert_open(Arr[x + 1] + y + 1, cur, endLNode, open_list, Arr);
//
//         if(x - 1 >= 0)
//             insert_open(Arr[x - 1] + y + 1, cur, endLNode, open_list, Arr);
     }

     if (x + 1 < MAP_MAX_X)
     {
         insert_open(Arr[x + 1] + y, cur, endLNode, open_list, Arr);

//         if(y - 1 >= 0)
//             insert_open(Arr[x + 1] + y - 1, cur, endLNode, open_list, Arr);
     }

     if (y - 1 >= 0)
     {
         insert_open(Arr[x] + y - 1, cur, endLNode, open_list, Arr);

//         if (x - 1 >= 0)
//             insert_open(Arr[x - 1] + y - 1, cur, endLNode, open_list, Arr);
     }

     if (x - 1 >= 0)
         insert_open(Arr[x - 1] + y, cur, endLNode, open_list, Arr);
 }
