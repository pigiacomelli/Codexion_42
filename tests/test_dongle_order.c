/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_dongle_order.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 10:30:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:30:00 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dongle_internal.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>

static void	init_test_dongles(t_dongle *dongles, t_scheduler scheduler)
{
	int	index;

	index = 0;
	while (index < 3)
	{
		dongles[index].owner_id = -1;
		dongles[index].available_at = 0;
		assert(heap_init(&dongles[index].waiting_requests, 2, scheduler)
			== 0);
		index++;
	}
}

static void	assert_grant_order(t_coder *first, t_coder *second,
		t_request *priority, t_request *waiting)
{
	first->second_dongle->owner_id = 2;
	assert(!dongle_pair_is_ready(first, priority));
	assert(!dongle_pair_is_ready(second, waiting));
	first->second_dongle->owner_id = -1;
	first->second_dongle->available_at = LONG_MAX;
	assert(!dongle_pair_is_ready(first, priority));
	assert(!dongle_pair_is_ready(second, waiting));
	first->second_dongle->available_at = 0;
	assert(dongle_pair_is_ready(first, priority));
	assert(!dongle_pair_is_ready(second, waiting));
	assert(heap_pop(&first->first_dongle->waiting_requests) == priority);
	assert(heap_pop(&first->second_dongle->waiting_requests) == priority);
	assert(dongle_pair_is_ready(second, waiting));
}

static void	test_pair_priority(t_scheduler scheduler, t_request priority,
		t_request waiting)
{
	t_dongle	dongles[3];
	t_coder		first;
	t_coder		second;
	long		now;

	now = get_time_ms();
	assert(now >= 0);
	priority.deadline += now;
	waiting.deadline += now;
	init_test_dongles(dongles, scheduler);
	first.first_dongle = &dongles[1];
	first.second_dongle = &dongles[2];
	second.first_dongle = &dongles[0];
	second.second_dongle = &dongles[1];
	assert(heap_push(&dongles[0].waiting_requests, &waiting) == 0);
	assert(heap_push(&dongles[1].waiting_requests, &waiting) == 0);
	assert(heap_push(&dongles[1].waiting_requests, &priority) == 0);
	assert(heap_push(&dongles[2].waiting_requests, &priority) == 0);
	assert_grant_order(&first, &second, &priority, &waiting);
	heap_destroy(&dongles[0].waiting_requests);
	heap_destroy(&dongles[1].waiting_requests);
	heap_destroy(&dongles[2].waiting_requests);
}

int	main(void)
{
	test_pair_priority(SCHEDULER_FIFO, (t_request){1, 0, 900,
		REQUEST_PENDING}, (t_request){0, 1, 100, REQUEST_PENDING});
	test_pair_priority(SCHEDULER_EDF, (t_request){1, 1, 100,
		REQUEST_PENDING}, (t_request){0, 0, 900, REQUEST_PENDING});
	printf("dongle order tests: OK\n");
	return (0);
}
