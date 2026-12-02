/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_pair_ready.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/26 14:30:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dongle_internal.h"

static int	dongle_is_ready(t_dongle *dongle, t_request *request, long now)
{
	return (dongle->owner_id == -1 && now >= dongle->available_at
		&& heap_peek(&dongle->waiting_requests) == request);
}

/*
** Must be called with both dongle mutexes locked.
*/
int	dongle_pair_is_ready(t_coder *coder, t_request *request)
{
	long	now;

	now = get_time_ms();
	return (now >= 0 && dongle_is_ready(coder->first_dongle, request, now)
		&& dongle_is_ready(coder->second_dongle, request, now));
}
