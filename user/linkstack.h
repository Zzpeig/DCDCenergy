#include "valtype.h"
#include <string.h>
#include <stdlib.h>

#define MAX_BATTERY_NUM 32




class stacknode
{
public:
	u8 charge_coe[MAX_BATTERY_NUM];
	stacknode* next;
};


class linkstack
{

public:
		linkstack(u8 size);
		u8 GetCount();
		bool push(const s8 *data);	//入栈
		bool pop();		//出栈

		bool GetTop(s8 *data);
		bool IsEmpty();	
		bool IsFull();
		
		~linkstack();
private:
		stacknode *top;
		u8 count;
		u8 maxsize;
		
		bool popbottom();
};


linkstack::linkstack(u8 size)
{
	this->top = NULL;
	this->count = 0;
	this->maxsize = size;
}

u8 linkstack::GetCount()
{
	return this->count;
}

bool linkstack::push(const s8 *data)
{
	if( IsFull() )
	{
		u8 ret = popbottom();
		if( ret == false )
				return false;
	}
	
	stacknode* newnode = (stacknode *)malloc( sizeof(stacknode) );//为新节点创建一块地址
	if( newnode == NULL )
			return false;
	
	//newnode->data = data;
	//strncpy( (char *)newnode->charge_coe, (char *)data->charge_coe, MAX_BATTERY_NUM );
	for (u8 i = 0; i < MAX_BATTERY_NUM; i++)
	{
		newnode->charge_coe[i] = data[i];
	}
	newnode->next = this->top;
	this->top = newnode;
	this->count++;
	return true;
}


bool linkstack::pop()
{
	if( this->IsEmpty() )
		return false;
	stacknode* tmp = this->top->next;
	delete this->top;
	this->count--;
	this->top = tmp;
	return true;
}

bool linkstack::GetTop(s8 *data)
{
	if( IsEmpty() )
		return false;
	for( u8 i = 0; i < MAX_BATTERY_NUM; i++ )
	{
			data[i] = this->top->charge_coe[i];
	}
	return true;
}

bool linkstack::IsEmpty()
{
	if (this->top == NULL)
		return true;
	else
	{
		return false;
	}
	
}

bool linkstack::IsFull()
{
	return this->count >= this->maxsize  ? true : false; 
}



linkstack::~linkstack()
{
	while (this->top != NULL)
	{
		stacknode* tmp = this->top->next;
		delete this->top;
		this->top = tmp;
	}
}


bool linkstack::popbottom()
{
	if( IsEmpty() )
		return false;
	else
	{
		if( this->count == 1 )
		{
				free( this->top );
				this->count--;
				this->top = NULL;
				return true;
		}
		else		//元素个数 > 2
		{
				stacknode *tmp = this->top;
				while( tmp->next->next != NULL )
				{
						tmp = tmp->next;
				}
				tmp->next = tmp->next->next;
				free( tmp->next );
				this->count--;
				return true;
		}
	}
	
}
