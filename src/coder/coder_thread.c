/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_thread.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 10:00:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "coder_internal.h"

static void	*coder_routine(void *argument)
{
	t_coder	*coder;

	coder = (t_coder *)argument;
	if (coder == NULL || coder_finished(coder))
		return (NULL);
	if (coder->left_dongle == coder->right_dongle)
	{
		coder_run_single(coder);
		return (NULL);
	}
	while (!simulation_stopped(coder->simulation)
		&& !coder_finished(coder))
	{
		if (coder_run_cycle(coder) != 0)
			break ;
	}
	return (NULL);
}

static int	start_index(int position, int count)
{
	if (position < count / 2)
		return (2 * position);
	if (count % 2 != 0 && position == count - 1)
		return (position);
	return (2 * (position - count / 2) + 1);
}

static void	join_started_coders(t_simulation *sim, int started_count)
{
	int	index;

	while (started_count > 0)
	{
		started_count--;
		index = start_index(started_count, sim->config.coder_count);
		pthread_join(sim->coders[index].thread, NULL);
	}
}

int	start_coders(t_simulation *sim)
{
	int	index;
	int	started_count;

	if (sim == NULL || sim->coders == NULL)
		return (1);
	started_count = 0;
	while (started_count < sim->config.coder_count)
	{
		index = start_index(started_count, sim->config.coder_count);
		sim->coders[index].start_position = started_count;
		if (pthread_create(&sim->coders[index].thread, NULL,
				coder_routine, &sim->coders[index]) != 0)
		{
			stop_simulation(sim, STOP_ERROR);
			join_started_coders(sim, started_count);
			return (1);
		}
		started_count++;
	}
	return (0);
}

void	join_coders(t_simulation *sim)
{
	int	index;

	if (sim == NULL || sim->coders == NULL)
		return ;
	index = 0;
	while (index < sim->config.coder_count)
	{
		pthread_join(sim->coders[index].thread, NULL);
		index++;
	}
}
