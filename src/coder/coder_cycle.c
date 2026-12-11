/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_cycle.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 10:00:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "coder_internal.h"

static void	mark_compile_completed(t_coder *coder)
{
	pthread_mutex_lock(&coder->mutex);
	coder->compile_count++;
	pthread_mutex_unlock(&coder->mutex);
}

int	coder_finished(t_coder *coder)
{
	int	finished;

	pthread_mutex_lock(&coder->mutex);
	finished = (coder->compile_count
			>= coder->simulation->config.required_compiles);
	pthread_mutex_unlock(&coder->mutex);
	return (finished);
}

static int	sleep_for_state(t_coder *coder, long duration)
{
	int	result;

	result = interruptible_sleep(coder->simulation, duration);
	if (result < 0)
	{
		stop_simulation(coder->simulation, STOP_ERROR);
		return (1);
	}
	return (result > 0);
}

static int	run_timed_state(t_coder *coder, const char *message, long duration)
{
	log_state(coder->simulation, coder->id, message);
	return (sleep_for_state(coder, duration));
}

int	coder_run_cycle(t_coder *coder)
{
	int	result;

	if (acquire_dongle_pair(coder) != 0)
		return (1);
	result = log_compile_start(coder);
	if (result != 0)
	{
		release_dongle_pair(coder);
		if (result < 0)
			stop_simulation(coder->simulation, STOP_ERROR);
		return (1);
	}
	if (sleep_for_state(coder,
			coder->simulation->config.compile_time) != 0)
	{
		release_dongle_pair(coder);
		return (1);
	}
	release_dongle_pair(coder);
	mark_compile_completed(coder);
	if (run_timed_state(coder, "is debugging",
			coder->simulation->config.debug_time) != 0)
		return (1);
	return (run_timed_state(coder, "is refactoring",
			coder->simulation->config.refactor_time));
}
