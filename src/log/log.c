/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 10:00:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

#include <stdio.h>

void	log_state(t_simulation *sim, int coder_id, const char *message)
{
	long	timestamp;

	pthread_mutex_lock(&sim->log_mutex);
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->stop_reason == STOP_NONE)
	{
		timestamp = get_elapsed_ms(sim);
		if (timestamp >= 0)
			printf("%ld %d %s\n", timestamp, coder_id + 1, message);
	}
	pthread_mutex_unlock(&sim->state_mutex);
	pthread_mutex_unlock(&sim->log_mutex);
}

/* The caller holds coder, log and state mutexes, in that order. */
static int	print_compile_start(t_coder *coder, t_simulation *sim)
{
	long	now;
	long	timestamp;
	int		id;

	now = get_time_ms();
	if (now < sim->start_time)
		return (-1);
	if (now - coder->last_compile_start >= sim->config.burnout_time)
		return (1);
	coder->last_compile_start = now;
	timestamp = now - sim->start_time;
	id = coder->id + 1;
	printf("%ld %d has taken a dongle\n", timestamp, id);
	printf("%ld %d has taken a dongle\n", timestamp, id);
	printf("%ld %d is compiling\n", timestamp, id);
	return (0);
}

int	log_compile_start(t_coder *coder)
{
	t_simulation	*sim;
	int				result;

	sim = coder->simulation;
	pthread_mutex_lock(&coder->mutex);
	pthread_mutex_lock(&sim->log_mutex);
	pthread_mutex_lock(&sim->state_mutex);
	result = 1;
	if (sim->stop_reason == STOP_NONE)
		result = print_compile_start(coder, sim);
	pthread_mutex_unlock(&sim->state_mutex);
	pthread_mutex_unlock(&sim->log_mutex);
	pthread_mutex_unlock(&coder->mutex);
	return (result);
}

void	log_burnout(t_simulation *sim, int coder_id)
{
	long	timestamp;

	pthread_mutex_lock(&sim->log_mutex);
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->stop_reason == STOP_NONE)
	{
		timestamp = get_elapsed_ms(sim);
		sim->stop_reason = STOP_BURNOUT;
		if (timestamp >= 0)
			printf("%ld %d burned out\n", timestamp, coder_id + 1);
		pthread_cond_broadcast(&sim->stop_condition);
	}
	pthread_mutex_unlock(&sim->state_mutex);
	pthread_mutex_unlock(&sim->log_mutex);
}
