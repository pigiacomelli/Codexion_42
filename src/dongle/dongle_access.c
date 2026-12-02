/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_access.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 10:00:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dongle_internal.h"

#include <limits.h>

/* The caller holds the mutex of each dongle involved in the request. */
int	dongle_enqueue_request(t_coder *coder, t_dongle *dongle,
		t_request *request)
{
	t_simulation	*sim;

	sim = coder->simulation;
	if (pthread_mutex_lock(&sim->state_mutex) != 0)
		return (1);
	request->sequence = sim->next_sequence++;
	if (sim->next_start == coder->start_position)
	{
		sim->next_start++;
		pthread_cond_broadcast(&sim->stop_condition);
	}
	pthread_mutex_unlock(&sim->state_mutex);
	return (heap_push(&dongle->waiting_requests, request));
}

int	acquire_dongle(t_coder *coder, t_dongle *dongle)
{
	t_request	request;

	if (dongle == NULL || dongle_prepare_request(&request, coder) != 0)
		return (1);
	if (pthread_mutex_lock(&dongle->mutex) != 0)
		return (1);
	if (dongle_enqueue_request(coder, dongle, &request) != 0)
	{
		pthread_mutex_unlock(&dongle->mutex);
		return (1);
	}
	if (dongle_wait_for_request(coder, dongle, &request) != 0)
		return (1);
	log_state(coder->simulation, coder->id, "has taken a dongle");
	return (0);
}

void	release_dongle(t_coder *coder, t_dongle *dongle)
{
	long	current_time;
	long	cooldown;

	if (coder == NULL || coder->simulation == NULL || dongle == NULL)
		return ;
	if (pthread_mutex_lock(&dongle->mutex) != 0)
		return ;
	if (dongle->owner_id != coder->id)
	{
		pthread_mutex_unlock(&dongle->mutex);
		return ;
	}
	current_time = get_time_ms();
	cooldown = coder->simulation->config.dongle_cooldown;
	dongle->owner_id = -1;
	if (current_time < 0 || cooldown > LONG_MAX - current_time)
		dongle->available_at = LONG_MAX;
	else
		dongle->available_at = current_time + cooldown;
	pthread_cond_broadcast(&dongle->condition);
	pthread_mutex_unlock(&dongle->mutex);
	if (current_time < 0)
		stop_simulation(coder->simulation, STOP_ERROR);
}
