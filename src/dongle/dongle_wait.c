/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_wait.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 10:00:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dongle_internal.h"

#include <errno.h>
#include <limits.h>
#include <time.h>

int	dongle_prepare_request(t_request *request, t_coder *coder)
{
	long	last_compile_start;
	long	burnout_time;

	if (request == NULL || coder == NULL || coder->simulation == NULL)
		return (1);
	request->coder_id = coder->id;
	request->state = REQUEST_PENDING;
	if (pthread_mutex_lock(&coder->mutex) != 0)
		return (1);
	last_compile_start = coder->last_compile_start;
	burnout_time = coder->simulation->config.burnout_time;
	if (burnout_time > LONG_MAX - last_compile_start)
		request->deadline = LONG_MAX;
	else
		request->deadline = last_compile_start + burnout_time;
	if (pthread_mutex_unlock(&coder->mutex) != 0)
		return (1);
	return (0);
}

int	dongle_timed_wait(t_dongle *dongle)
{
	struct timespec	deadline;
	int				result;

	if (clock_gettime(CLOCK_REALTIME, &deadline) != 0)
		return (1);
	deadline.tv_nsec += 1000000L;
	if (deadline.tv_nsec >= 1000000000L)
	{
		deadline.tv_sec++;
		deadline.tv_nsec -= 1000000000L;
	}
	result = pthread_cond_timedwait(&dongle->condition,
			&dongle->mutex, &deadline);
	if (result != 0 && result != ETIMEDOUT)
		return (1);
	return (0);
}

static int	request_can_be_granted(t_dongle *dongle, t_request *request)
{
	long	current_time;

	if (dongle->owner_id != -1
		|| heap_peek(&dongle->waiting_requests) != request)
		return (0);
	current_time = get_time_ms();
	if (current_time < 0 || current_time < dongle->available_at)
		return (0);
	return (1);
}

static int	cancel_request(t_coder *coder, t_dongle *dongle,
		t_request *request, int internal_error)
{
	request->state = REQUEST_CANCELLED;
	heap_remove(&dongle->waiting_requests, request);
	pthread_cond_broadcast(&dongle->condition);
	pthread_mutex_unlock(&dongle->mutex);
	if (internal_error)
		stop_simulation(coder->simulation, STOP_ERROR);
	return (1);
}

int	dongle_wait_for_request(t_coder *coder, t_dongle *dongle,
		t_request *request)
{
	while (!request_can_be_granted(dongle, request))
	{
		if (simulation_stopped(coder->simulation))
			return (cancel_request(coder, dongle, request, 0));
		if (dongle_timed_wait(dongle) != 0)
			return (cancel_request(coder, dongle, request, 1));
	}
	if (simulation_stopped(coder->simulation))
		return (cancel_request(coder, dongle, request, 0));
	if (heap_pop(&dongle->waiting_requests) != request)
		return (cancel_request(coder, dongle, request, 1));
	request->state = REQUEST_GRANTED;
	dongle->owner_id = coder->id;
	pthread_mutex_unlock(&dongle->mutex);
	return (0);
}
