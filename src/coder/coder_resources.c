/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_resources.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pgiacome <pgiacome@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 10:00:00 by pgiacome          #+#    #+#             */
/*   Updated: 2026/12/02 10:12:05 by pgiacome         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	release_dongle_pair(t_coder *coder)
{
	if (coder == NULL || coder->first_dongle == NULL
		|| coder->second_dongle == NULL
		|| coder->first_dongle == coder->second_dongle)
		return ;
	release_dongle(coder, coder->second_dongle);
	release_dongle(coder, coder->first_dongle);
}
