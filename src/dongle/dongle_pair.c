/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_pair.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/26 14:20:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dongle_internal.h"

static void	unlock_pair(t_coder *coder)
{
	pthread_mutex_unlock(&coder->second_dongle->mutex);
	pthread_mutex_unlock(&coder->first_dongle->mutex);
}

static int	wait_for_first_request_turn(t_coder *coder)
{
	t_simulation	*sim;
	int				result;
	int				stopped;

	sim = coder->simulation;
	if (pthread_mutex_lock(&sim->state_mutex) != 0)
		return (1);
	result = 0;
	while (sim->next_start < coder->start_position
		&& sim->stop_reason == STOP_NONE && result == 0)
		result = pthread_cond_wait(&sim->stop_condition, &sim->state_mutex);
	stopped = (sim->stop_reason != STOP_NONE);
	pthread_mutex_unlock(&sim->state_mutex);
	if (result != 0)
		stop_simulation(sim, STOP_ERROR);
	return (stopped || result != 0);
}

/*
** Locks both dongles (always by increasing ID) and registers the same
** request in both waiting heaps. On success both mutexes stay locked.
*/
static int	push_pair(t_coder *coder, t_request *request)
{
	if (coder->first_dongle == NULL || coder->second_dongle == NULL
		|| coder->first_dongle == coder->second_dongle)
		return (1);
	pthread_mutex_lock(&coder->first_dongle->mutex);
	pthread_mutex_lock(&coder->second_dongle->mutex);
	if (dongle_enqueue_request(coder, coder->first_dongle,
			request) != 0)
	{
		unlock_pair(coder);
		return (1);
	}
	if (heap_push(&coder->second_dongle->waiting_requests, request) != 0)
	{
		heap_remove(&coder->first_dongle->waiting_requests, request);
		unlock_pair(coder);
		return (1);
	}
	return (0);
}

/*
** status: 0 = granted, 1 = cancelled (simulation stopped), -1 = error.
*/
static int	finish_pair(t_coder *coder, t_request *request, int status)
{
	heap_remove(&coder->first_dongle->waiting_requests, request);
	heap_remove(&coder->second_dongle->waiting_requests, request);
	if (status == 0)
	{
		request->state = REQUEST_GRANTED;
		coder->first_dongle->owner_id = coder->id;
		coder->second_dongle->owner_id = coder->id;
	}
	else
		request->state = REQUEST_CANCELLED;
	pthread_cond_broadcast(&coder->first_dongle->condition);
	pthread_cond_broadcast(&coder->second_dongle->condition);
	unlock_pair(coder);
	if (status < 0)
		stop_simulation(coder->simulation, STOP_ERROR);
	if (status != 0)
		return (1);
	log_state(coder->simulation, coder->id, "has taken a dongle");
	log_state(coder->simulation, coder->id, "has taken a dongle");
	return (0);
}

/*
** The request waits in both heaps at the same time and both dongles are
** taken atomically, so a coder never holds one dongle while waiting for
** the other (no hold and wait). The request must lead both waiting heaps.
*/
int	acquire_dongle_pair(t_coder *coder)
{
	t_request	request;
	int			status;

	if (wait_for_first_request_turn(coder) != 0)
		return (1);
	if (dongle_prepare_request(&request, coder) != 0
		|| push_pair(coder, &request) != 0)
	{
		stop_simulation(coder->simulation, STOP_ERROR);
		return (1);
	}
	status = 0;
	while (status == 0 && !simulation_stopped(coder->simulation)
		&& !dongle_pair_is_ready(coder, &request))
	{
		pthread_mutex_unlock(&coder->second_dongle->mutex);
		if (dongle_timed_wait(coder->first_dongle) != 0)
			status = -1;
		pthread_mutex_lock(&coder->second_dongle->mutex);
	}
	if (status == 0 && simulation_stopped(coder->simulation))
		status = 1;
	return (finish_pair(coder, &request, status));
}
