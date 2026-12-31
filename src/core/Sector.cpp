// CSector
#include "world.h"

void
CSector::HideEntityAgain()
{
	CPtrNode *node = m_lists[ENTITYLIST_BUILDINGS].first;
	m_lists[ENTITYLIST_BUILDINGS].RemoveNode(node);
	m_lists[ENTITYLIST_11].InsertNode(node);
}

void
CSector::ShowHiddenEntity()
{
	CPtrNode *node = m_lists[ENTITYLIST_11].first;
	m_lists[ENTITYLIST_11].RemoveNode(node);
	m_lists[ENTITYLIST_BUILDINGS].InsertNode(node);
}
